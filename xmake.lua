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

for _, file in ipairs(os.files("tests/*_tests.cpp")) do
    target(path.basename(file))
        set_kind("binary")
        add_deps("bm")
        add_files(file)
        add_tests("default", {
            realtime_output = true
        })
end
