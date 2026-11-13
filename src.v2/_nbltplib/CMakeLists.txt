cmake_minimum_required(VERSION 3.15)  # Ensure CMake is recent enough
set(CMAKE_SHARED_LIBRARY_PREFIX "")
set(FETCHCONTENT_QUIET FALSE)

find_package(Python 3.8
  REQUIRED COMPONENTS Interpreter Development.Module
  OPTIONAL_COMPONENTS Development.SABIModule)

################################################################################
# Download nanobind from GitHub
FetchContent_Declare(
	nanobind
	GIT_REPOSITORY https://github.com/wjakob/nanobind.git
	GIT_TAG        v2.14.0
	GIT_PROGRESS   TRUE
)
FetchContent_MakeAvailable(nanobind)

################################################################################
#find_package(nanobind CONFIG REQUIRED)
nanobind_add_module(
	# name of the extension:
	_nbltplib
	
	# flags:
	STABLE_ABI
	NB_STATIC

	# source code goes here:
	_nbltplib.cxx
	dll_funcs.cxx
	
	def_csections.cxx
	
	grid_cfg.cxx
	def_grid.cxx
	
	pstore_cfg.cxx
	def_pstore.cxx
	
	vcache_cfg.cxx
	def_vcache.cxx
	
	poisson_eq_cfg.cxx
	def_poisson_eq.cxx
)

nanobind_add_stub (
	_nbltplib_stub
	MODULE _nbltplib
	OUTPUT _nbltplib.pyi
	PYTHON_PATH $TARGET_FILE_DIR:_nbltplib
	DEPENDS _nbltplib
)


################################################################################

# https://github.com/wjakob/nanobind/blob/v2.12.0/docs/api_cmake.rst

#~ set_target_properties(_nbltplib PROPERTIES LIBRARY_OUTPUT_NAME "_nbltplib")

#~ set_target_properties(_nbltplib PROPERTIES POSITION_INDEPENDENT_CODE ON)

#~ target_link_libraries(_nbltplib PRIVATE nanobind)

target_include_directories(_nbltplib PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_options(_nbltplib PRIVATE
	$<$<C_COMPILER_ID:GNU>:-Wall -Wpedantic -Werror -O3>
	$<$<C_COMPILER_ID:Clang>:-Wall -Wpedantic -Werror -O3>
	$<$<C_COMPILER_ID:MSVC>:/Wall /WX /O2>
)
