from conan.tools.cmake import CMake, CMakeConfigDeps, CMakeToolchain
from conan.tools.files import copy

from conanfile_base import CPPythonBase


class MyProject(CPPythonBase):
    name = 'periapsis'
    version = '1.0'
    settings = 'os', 'compiler', 'build_type', 'arch'
    options = {'instrumentation': ['auto', True, False]}
    default_options = {'instrumentation': 'auto'}
    exports = 'conanfile_base.py'

    def layout(self):
        super().layout()

    def _auto_instrumentation(self, build_type):
        """Resolve the default policy for the consumer's configuration."""
        configuration = self.conf.get('user.synodic:configuration', default=str(build_type))
        return configuration in {'Debug', 'Development'}

    def package_id(self):
        """Distinguish automatic policies that use the same Conan build type."""
        if str(self.info.options.instrumentation) == 'auto':
            enabled = self._auto_instrumentation(self.info.settings.build_type)
            self.info.conf.define('user.synodic:instrumentation', enabled)

    def generate(self):
        deps = CMakeConfigDeps(self)
        deps.generate()
        tc = CMakeToolchain(self)
        tc.user_presets_path = False
        policy = str(self.options.instrumentation)
        enabled = policy == 'True' or (policy == 'auto' and self._auto_instrumentation(self.settings.build_type))
        tc.variables['PERIAPSIS_INSTRUMENTATION'] = 'ON' if enabled else 'OFF'
        tc.generate()

    def requirements(self):
        super().requirements()

    def build_requirements(self):
        super().build_requirements()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.set_property('cmake_find_mode', 'none')
        self.cpp_info.set_property('cmake_file_name', 'periapsis')
        self.cpp_info.set_property('cmake_target_name', 'synodic::periapsis')
        self.cpp_info.builddirs = ['lib/cmake/periapsis']

    def export_sources(self):
        copy(self, 'CMakeLists.txt', src=self.recipe_folder, dst=self.export_sources_folder)
        copy(self, 'src/*', src=self.recipe_folder, dst=self.export_sources_folder)
        copy(
            self,
            'tool/cmake/periapsisConfig.cmake.in',
            src=self.recipe_folder,
            dst=self.export_sources_folder,
        )
