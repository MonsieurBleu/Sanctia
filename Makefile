ifeq ($(OS),Windows_NT)
	GEXEC_WIN_RELEASE = Sanctia_WIN64_RELEASE.exe
	GEXEC_WIN_DEBUG = Sanctia_WIN64_DEBUG.exe
	GEXEC_RELEASE = $(GEXEC_WIN_RELEASE)
	GEXEC_DEBUG = $(GEXEC_WIN_DEBUG)
else
	GEXEC_UNIX_RELEASE = Sanctia_LINUX_RELEASE
	GEXEC_UNIX_DEBUG = Sanctia_LINUX_DEBUG
	GEXEC_RELEASE = $(GEXEC_UNIX_RELEASE)
	GEXEC_DEBUG = $(GEXEC_UNIX_DEBUG)
endif

CC = clang++

MAKE_FLAGS_DEBUG = --no-print-directory CC="$(CC)" BUILD_DIR="Sanctia-Release" GEXEC="$(GEXEC_DEBUG)"
MAKE_FLAGS_RELEASE = --no-print-directory CC="$(CC)" BUILD_DIR="Sanctia-Release" GEXEC="$(GEXEC_RELEASE)"
MAKE_FLAGS_WIN_RELEASE = --no-print-directory CC="$(CC) --target=x86_64-w64-windows-gnu -femulated-tls" BUILD_DIR="Sanctia-Release" GEXEC="$(GEXEC_WIN_RELEASE)"

MAKE_PARALLEL = -j8 -k
MAKE_PARALLEL_LIGHT = -j4 -k


default : build-debug 

build-all-plateforms : clean build-windows-release clean2 build-release

run :
ifeq ($(OS),Windows_NT)
	cd Sanctia-Release && $(GEXEC)
else
	cd Sanctia-Release && LD_LIBRARY_PATH=$$PWD/lib ./$(GEXEC_DEBUG)
endif

run-debug :
ifeq ($(OS),Windows_NT)
	@cd Sanctia-Release && gdb $(GEXEC)
else
	@cd Sanctia-Release && LD_LIBRARY_PATH=$$PWD/lib gdb ./$(GEXEC_DEBUG)
endif

run-windows : 
	@cd Sanctia-Release && wine ./Sanctia_WIN64.exe

run-windows-debug : 
	@cd Sanctia-Release && winedbg --gdb  ./Sanctia_WIN64.exe

build-debug : 
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_DEBUG) $(MAKE_PARALLEL) OPTFLAGS="-g -DSANCTIA_DEBUG"

build-debug-light : 
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_DEBUG) $(MAKE_PARALLEL_LIGHT) OPTFLAGS="-g -DSANCTIA_DEBUG"

build-debug-linear : 
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_DEBUG) OPTFLAGS="-g -DSANCTIA_DEBUG" GEXEC:="_DEBUG"

build-debug-fast :
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_DEBUG) $(MAKE_PARALLEL) OPTFLAGS="-g -O3 -ffast-math -DSANCTIA_DEBUG"

build-debug-fast-light :
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_DEBUG) $(MAKE_PARALLEL_LIGHT) OPTFLAGS="-g -O3 -ffast-math -DSANCTIA_DEBUG"

build-release : 
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_RELEASE) $(MAKE_PARALLEL) OPTFLAGS="-O3 -ffast-math -Os"

build-release-light :
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_RELEASE) $(MAKE_PARALLEL_LIGHT) OPTFLAGS="-O3 -ffast-math"

clean : 
	@$(MAKE) -C ./Engine clean $(MAKE_FLAGS_DEBUG)

clean2 : 
	@$(MAKE) -C ./Engine clean $(MAKE_FLAGS_DEBUG)


build-windows-release : 
# 	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_WIN) $(MAKE_PARALLEL) OPTFLAGS="-O3 -ffast-math -s -Os -Oz -ffunction-sections -fdata-sections"
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_WIN_RELEASE) $(MAKE_PARALLEL) OPTFLAGS="-O3 -ffast-math -s -Os -Oz -ffunction-sections -fdata-sections"

build-windows-debug : 
	@$(MAKE) -C ./Engine game $(MAKE_FLAGS_WIN_RELEASE) $(MAKE_PARALLEL) OPTFLAGS="-g"



package-all-plateforms :
	rm -rf "Public Release"
	mkdir "Public Release"
	cp -R Sanctia-Release "Public Release/Sanctia Windows"
	cp -R Sanctia-Release "Public Release/Sanctia Linux"
	find "Public Release/Sanctia Linux" -name "*.exe" -type f -delete
	find "Public Release/Sanctia Linux" -name "*.dll*" -type f -delete
	find "Public Release/Sanctia Linux" -name "*3dll*" -type f -delete
	find "Public Release/Sanctia Linux" -name "*.lib" -type f -delete
	find "Public Release/Sanctia Linux" -name "*_WIN64_*.*" -type f -delete
	find "Public Release/Sanctia Linux" -name ".git*" -type f -delete
	find "Public Release/Sanctia Windows" -name ".git*" -type f -delete
	find "Public Release/Sanctia Windows" -name "*_UNIX_*" -type f -delete
	rm -rf "Public Release/Sanctia Windows/lib"
	rm -rf "Public Release/Sanctia Windows/Import"
	rm -rf "Public Release/Sanctia Linux/Import"
	cd "Public Release" && zip -r "Sanctia Linux.zip" "Sanctia Linux/"
	cd "Public Release" && zip -r "Sanctia Windows.zip" "Sanctia Windows/"