# jsoncpp 1.9.6 (vendored)

Source: https://github.com/open-source-parsers/jsoncpp, tag `1.9.6`.
License: see `LICENSE` next to this file (MIT / public domain).

Only what the solution compiles is kept: `include/json/*.h` and the three
translation units in `src/lib_json/` (`json_reader.cpp`, `json_value.cpp`,
`json_writer.cpp`, plus their private headers). The projects include
`ThirdParty/jsoncpp/include` and compile those three `.cpp` files directly
into `hmeditor.dll`, the Demo and the regression harness, so a fresh clone
builds with nothing else installed.

To update: replace `include/` and `src/lib_json/` with the new tag's copies.
