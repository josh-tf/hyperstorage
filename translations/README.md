# Languages

English only so far. One `.po` file per language goes here, in the languages the other Hyper mods have: `de`, `es-ES`, `fr`, `it`, `ja`, `ko`, `pl`, `pt-BR`, `ru`, `uk`, `zh-Hans`, `zh-Hant`.

`python3 scripts/localize.py` writes `en.po` from the source, and so does the build. To add another, copy `en.po` to its code, translate each `msgstr` and run it again.
