from conan import ConanFile

class GeminiOrderbook(ConanFile):
    name = "GeminiOrderbook"
    version = "0.1"

    settings = "os", "compiler", "build_type", "arch"

    requires = (
        "spdlog/1.16.0",
        "gtest/1.17.0",
        "nlohmann_json/3.12.0",
        "boost/1.84.0",
        "openssl/3.6.0",
    )

    generators = (
        "CMakeDeps",
        "CMakeToolchain",
    )