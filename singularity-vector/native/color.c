#define _GNU_SOURCE
#include <foundation/runtime.h>
#include <lcms2.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tiffio.h>

typedef struct {
    cmsHPROFILE srgb;
    cmsHPROFILE cmyk;
    cmsHTRANSFORM to_cmyk;
    cmsHTRANSFORM to_rgb;
    cmsHTRANSFORM proof;
    uint8_t *data;
    size_t length;
} vector_cms;

static double clamped(double value)
{
    return value < 0.0 ? 0.0 : value > 1.0 ? 1.0 : value;
}

static uint8_t divided(int value, int alpha)
{
    int result = value * 255 / alpha;
    return (uint8_t)(result > 255 ? 255 : result);
}

static int read_file(const char *path, uint8_t **data, size_t *length)
{
    FILE *file = fopen(path, "rb");
    long size;
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    *data = malloc((size_t)size + 1);
    *length = *data ? fread(*data, 1, (size_t)size, file) : 0;
    fclose(file);
    return *data != NULL;
}

uint64_t vector_cms_open(const fdn_string *profile)
{
    vector_cms *cms = calloc(1, sizeof *cms);
    if (!cms)
        return 0;
    cms->srgb = cmsCreate_sRGBProfile();
    if (profile->length > 0) {
        char *path = strndup(profile->data, profile->length);
        if (path && read_file(path, &cms->data, &cms->length)) {
            cms->cmyk = cmsOpenProfileFromMem(cms->data, (cmsUInt32Number)cms->length);
            if (cms->cmyk && cmsGetColorSpace(cms->cmyk) != cmsSigCmykData) {
                cmsCloseProfile(cms->cmyk);
                cms->cmyk = NULL;
            }
        }
        free(path);
    }
    if (cms->cmyk) {
        cms->to_cmyk = cmsCreateTransform(cms->srgb, TYPE_RGB_DBL, cms->cmyk, TYPE_CMYK_DBL, INTENT_RELATIVE_COLORIMETRIC,
                                          cmsFLAGS_BLACKPOINTCOMPENSATION);
        cms->to_rgb = cmsCreateTransform(cms->cmyk, TYPE_CMYK_DBL, cms->srgb, TYPE_RGB_DBL, INTENT_RELATIVE_COLORIMETRIC,
                                         cmsFLAGS_BLACKPOINTCOMPENSATION);
        cms->proof = cmsCreateProofingTransform(cms->srgb, TYPE_BGRA_8, cms->srgb, TYPE_BGRA_8, cms->cmyk,
                                                INTENT_RELATIVE_COLORIMETRIC, INTENT_RELATIVE_COLORIMETRIC,
                                                cmsFLAGS_SOFTPROOFING | cmsFLAGS_COPY_ALPHA);
    }
    return (uint64_t)(uintptr_t)cms;
}

void vector_cms_close(uint64_t handle)
{
    vector_cms *cms = (vector_cms *)(uintptr_t)handle;
    if (!cms)
        return;
    if (cms->to_cmyk)
        cmsDeleteTransform(cms->to_cmyk);
    if (cms->to_rgb)
        cmsDeleteTransform(cms->to_rgb);
    if (cms->proof)
        cmsDeleteTransform(cms->proof);
    if (cms->cmyk)
        cmsCloseProfile(cms->cmyk);
    if (cms->srgb)
        cmsCloseProfile(cms->srgb);
    free(cms->data);
    free(cms);
}

int32_t vector_cms_has_profile(uint64_t handle)
{
    vector_cms *cms = (vector_cms *)(uintptr_t)handle;
    return cms && cms->to_cmyk && cms->to_rgb;
}

const uint8_t *vector_cms_profile_data(uint64_t handle)
{
    vector_cms *cms = (vector_cms *)(uintptr_t)handle;
    return cms && cms->cmyk ? cms->data : NULL;
}

uint64_t vector_cms_profile_size(uint64_t handle)
{
    vector_cms *cms = (vector_cms *)(uintptr_t)handle;
    return cms && cms->cmyk ? cms->length : 0;
}

void vector_cms_rgb_to_cmyk(uint64_t handle, double r, double g, double b, double *c, double *m, double *y, double *k)
{
    vector_cms *cms = (vector_cms *)(uintptr_t)handle;
    if (cms && cms->to_cmyk) {
        double in[3] = {r, g, b};
        double out[4];
        cmsDoTransform(cms->to_cmyk, in, out, 1);
        *c = out[0] / 100.0;
        *m = out[1] / 100.0;
        *y = out[2] / 100.0;
        *k = out[3] / 100.0;
        return;
    }
    double most = g > b ? g : b;
    double kk = 1.0 - (r > most ? r : most);
    *k = kk;
    if (kk >= 1.0) {
        *c = *m = *y = 0;
        return;
    }
    *c = (1.0 - r - kk) / (1.0 - kk);
    *m = (1.0 - g - kk) / (1.0 - kk);
    *y = (1.0 - b - kk) / (1.0 - kk);
}

void vector_cms_cmyk_to_rgb(uint64_t handle, double c, double m, double y, double k, double *r, double *g, double *b)
{
    vector_cms *cms = (vector_cms *)(uintptr_t)handle;
    if (cms && cms->to_rgb) {
        double in[4] = {c * 100.0, m * 100.0, y * 100.0, k * 100.0};
        double out[3];
        cmsDoTransform(cms->to_rgb, in, out, 1);
        *r = clamped(out[0]);
        *g = clamped(out[1]);
        *b = clamped(out[2]);
        return;
    }
    *r = (1.0 - c) * (1.0 - k);
    *g = (1.0 - m) * (1.0 - k);
    *b = (1.0 - y) * (1.0 - k);
}

void vector_cms_proof(uint64_t handle, uint8_t *data, int32_t width, int32_t height)
{
    vector_cms *cms = (vector_cms *)(uintptr_t)handle;
    for (int32_t line = 0; line < height; line++) {
        uint8_t *row = data + (size_t)line * (size_t)width * 4;
        for (int32_t x = 0; x < width; x++) {
            uint8_t *p = row + x * 4;
            int a = p[3];
            if (a > 0 && a < 255) {
                p[0] = divided(p[0], a);
                p[1] = divided(p[1], a);
                p[2] = divided(p[2], a);
            }
        }
        if (cms && cms->proof) {
            cmsDoTransform(cms->proof, row, row, (cmsUInt32Number)width);
        } else {
            for (int32_t x = 0; x < width; x++) {
                uint8_t *p = row + x * 4;
                double c, m, y, k, r, g, b;
                vector_cms_rgb_to_cmyk(0, p[2] / 255.0, p[1] / 255.0, p[0] / 255.0, &c, &m, &y, &k);
                vector_cms_cmyk_to_rgb(0, c * 0.92, m * 0.9, y, k * 0.95, &r, &g, &b);
                p[0] = (uint8_t)(b * 255.0 + 0.5);
                p[1] = (uint8_t)(g * 255.0 + 0.5);
                p[2] = (uint8_t)(r * 255.0 + 0.5);
            }
        }
        for (int32_t x = 0; x < width; x++) {
            uint8_t *p = row + x * 4;
            int a = p[3];
            if (a < 255) {
                p[0] = (uint8_t)(p[0] * a / 255);
                p[1] = (uint8_t)(p[1] * a / 255);
                p[2] = (uint8_t)(p[2] * a / 255);
            }
        }
    }
}

int32_t vector_tiff_cmyk(const fdn_string *target, const uint8_t *cmyk, int32_t width, int32_t height,
                         const uint8_t *profile, uint64_t profile_length, double dpi)
{
    char *path = strndup(target->data ? target->data : "", target->length);
    TIFF *tif = path ? TIFFOpen(path, "w") : NULL;
    free(path);
    if (!tif)
        return 0;
    TIFFSetField(tif, TIFFTAG_IMAGEWIDTH, width);
    TIFFSetField(tif, TIFFTAG_IMAGELENGTH, height);
    TIFFSetField(tif, TIFFTAG_SAMPLESPERPIXEL, 4);
    TIFFSetField(tif, TIFFTAG_BITSPERSAMPLE, 8);
    TIFFSetField(tif, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_SEPARATED);
    TIFFSetField(tif, TIFFTAG_INKSET, INKSET_CMYK);
    TIFFSetField(tif, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    TIFFSetField(tif, TIFFTAG_COMPRESSION, COMPRESSION_LZW);
    TIFFSetField(tif, TIFFTAG_XRESOLUTION, (float)dpi);
    TIFFSetField(tif, TIFFTAG_YRESOLUTION, (float)dpi);
    TIFFSetField(tif, TIFFTAG_RESOLUTIONUNIT, RESUNIT_INCH);
    TIFFSetField(tif, TIFFTAG_ROWSPERSTRIP, TIFFDefaultStripSize(tif, 0));
    if (profile && profile_length > 0)
        TIFFSetField(tif, TIFFTAG_ICCPROFILE, (uint32_t)profile_length, profile);
    for (int32_t y = 0; y < height; y++) {
        if (TIFFWriteScanline(tif, (void *)(cmyk + (size_t)y * (size_t)width * 4), (uint32_t)y, 0) < 0) {
            TIFFClose(tif);
            return 0;
        }
    }
    TIFFClose(tif);
    return 1;
}
