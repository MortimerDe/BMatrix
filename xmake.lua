set_project("bmatrix")
set_xmakever("3.0.6")
set_languages("c++23")
set_warnings("all", "extra")

add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {outputdir = ".vscode"})

target("bm")
    set_kind("static")
    add_files("src/*.cpp")
    add_includedirs("inc", {public=true})

target("bm_tests")
    set_kind("binary")
    add_deps("bm")
    add_includedirs("src")
    add_files("tests/scalar.cpp")
    add_tests("scalar_weight")