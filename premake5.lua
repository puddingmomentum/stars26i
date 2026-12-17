-- Usage:
--   premake5 gmake                   native build (Linux, or MinGW/MSYS2 on Windows)
--   premake5 --mxe gmake             cross-compile for Windows from Linux with MXE
--   premake5 vs2022                  Visual Studio (needs an MSVC GTK build, e.g. gvsbuild,
--                                    with its pkg-config on PATH)
--   premake5 distclean               remove bin/, obj/ and generated project files

newoption({
	trigger = "mxe",
	description = "Cross-compile for Windows using the MXE x86_64 static toolchain",
})

newaction({
	trigger = "distclean",
	description = "Remove all binaries, intermediate files, and generated project files",
	execute = function()
		print("Cleaning build artifacts...")
		for _, dir in ipairs({ "bin", "obj", "build" }) do
			if os.isdir(dir) then
				local ok, err = os.rmdir(dir)
				if not ok then
					print("  failed to remove " .. dir .. ": " .. tostring(err))
				end
			end
		end
		print("Done.")
	end,
})

-- Cross-compiling with MXE always targets Windows.
if _OPTIONS["mxe"] then
	_TARGET_OS = "windows"
end

local MXE_PREFIX = "x86_64-w64-mingw32.static-"

-- Query pkg-config for GTK 3 and split the result into premake fields.
-- Only runs when a project is actually being generated.
local function gtk_flags()
	local pkgconfig = _OPTIONS["mxe"] and (MXE_PREFIX .. "pkg-config") or "pkg-config"

	local function query(args)
		local handle = io.popen(pkgconfig .. " " .. args .. " gtk+-3.0")
		local output = handle and handle:read("*a") or ""
		local ok = handle and handle:close()
		output = output:gsub("%s+$", "")
		if not ok or output == "" then
			error(
				"'"
					.. pkgconfig
					.. " "
					.. args
					.. " gtk+-3.0' failed. "
					.. "Install GTK 3 development files and make sure pkg-config can find them.",
				0
			)
		end
		return output
	end

	local flags = { includedirs = {}, cflags = {}, libdirs = {}, links = {}, ldflags = {} }

	for token in query("--cflags"):gmatch("%S+") do
		if token:startswith("-I") then
			table.insert(flags.includedirs, token:sub(3))
		else
			table.insert(flags.cflags, token)
		end
	end

	for token in query("--libs"):gmatch("%S+") do
		if token:startswith("-L") then
			table.insert(flags.libdirs, token:sub(3))
		elseif token:startswith("-l") then
			table.insert(flags.links, token:sub(3))
		else
			table.insert(flags.ldflags, token)
		end
	end

	return flags
end

workspace("StarsProject")
do
	configurations({ "Debug", "Release" })
	platforms({ "x64" })
	location("build")
end

project("stars")
do
	kind("WindowedApp")
	language("C++")
	cppdialect("C++23")
	architecture("x86_64")

	targetdir("bin/%{cfg.buildcfg}-%{cfg.system}")
	objdir("obj/%{cfg.buildcfg}-%{cfg.system}")
	includedirs({ "include" })

	files({
		"src/**.cpp",
		"include/**.h",
	})

	-- GTK 3 on every platform
	if _ACTION and _ACTION ~= "distclean" then
		local gtk = gtk_flags()

		-- Use includedirs (not externalincludedirs) because -isystem on a standard
		-- system include dir (e.g. /ucrt64/include from MSYS2 pkg-config) breaks
		-- GCC's #include_next <stdlib.h> in <cstdlib>.
		includedirs(gtk.includedirs)
		libdirs(gtk.libdirs)
		links(gtk.links)

		-- Remaining flags (e.g. -pthread, -mms-bitfields) are GCC-style;
		-- MSVC would reject them.
		filter("toolset:not msc*")
		do
			buildoptions(gtk.cflags)
			linkoptions(gtk.ldflags)
		end
		filter({})
	end

	filter("options:mxe")
	do
		toolset("gcc")
		gccprefix(MXE_PREFIX)
	end

	filter("action:vs*")
	do
		toolset("msc")
	end

	-- Copy runtime resources next to the executable.
	-- Visual Studio runs post-build steps in cmd.exe; premake's {..} commands
	-- translate to cmd equivalents. MKDIR first so RMDIR never fails on a
	-- missing directory.
	filter("action:vs*")
	do
		postbuildcommands({
			'{MKDIR} "%{cfg.targetdir}/resources"',
			'{RMDIR} "%{cfg.targetdir}/resources"',
			'{COPYDIR} "%{path.getabsolute(\'resources\')}" "%{cfg.targetdir}/resources"',
		})
	end

	-- Makefiles are expected to run under a POSIX shell (Linux, MSYS2/MinGW, MXE).
	filter("action:not vs*")
	do
		postbuildcommands({
			'rm -rf "%{cfg.targetdir}/resources"',
			'cp -r "%{path.getabsolute(\'resources\')}" "%{cfg.targetdir}/resources"',
		})
	end

	filter("configurations:Debug")
	do
		symbols("On")
		defines({ "DEBUG" })
	end

	filter("configurations:Release")
	do
		optimize("On")
		defines({ "NDEBUG" })
	end

	filter({})
end
