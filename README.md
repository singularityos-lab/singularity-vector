# singularity-vector

> [!IMPORTANT]
> Report bugs and request features in the
> [Singularity Desktop tracker](https://github.com/singularityos-lab/singularity-desktop/issues/new/choose).

Vector for the [Singularity Desktop Environment](https://github.com/singularityos-lab): create illustrations, icons, and scalable graphics.

## Requirements

- [Meson](https://mesonbuild.com/) ≥ 1.0
- [Foundation](https://github.com/mirkobrombin/foundation) compiler
- [SIT](https://github.com/singularityos-lab/sit)
- [libsinty](https://github.com/singularityos-lab/libsinty)
- lcms2 and libtiff-4

## Build & Install

```sh
meson setup build
meson compile -C build
meson install -C build
```

## Plugins

Vector loads command and export plugins from `libdir/singularity-vector/plugins`. A plugin is a `.plugin` description and a shared library with the C functions declared in `vector_plugin.h`. `star-burst` is a complete example.

## Third-party code

- The vector engine is built from [singularity-draw](https://github.com/singularityos-lab/singularity-draw), whose Visio VSD reader (`draw/src/io_vsd.fn`) is derived from [libvisio](https://git.libreoffice.org/libvisio) and stays under the Mozilla Public License 2.0.

## License

GPL-3.0-only - see [LICENSE](LICENSE).

## Use of Generative AI

Maintainers may use generative AI tools as assistants while working on singularity-vector. Non-trivial assisted commits disclose the tool, model, and scope of the work.

AI tools may assist with code comments, documentation, repetitive code, and issue triage. Maintainers make project decisions and review every assisted change before it is merged.

Use these trailers for non-trivial assisted commits:

```plain
Assisted-by: <tool>:<model-version>
AI-Scope: <what the tool generated and the prompt or a short prompt summary>
```

Single-line completions, renames, and formatting changes do not need trailers.

Coding agents must also follow [AGENTS.md](AGENTS.md) before changing files,
creating commits, or opening pull requests.
