# The official prebuilt release avoids rebuilding Gradle/JDK on this macOS.
class Mak4Ghidra < Formula
  desc "Ghidra official binary distribution for mak4 research"
  homepage "https://ghidra-sre.org"
  url "https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_12.1.4_build/ghidra_12.1.4_PUBLIC_20260921.zip"
  version "12.1.4"
  sha256 "ddac49f903da9d5bac833e5cc79395098b9c33cfd3279be5f31bd00387d2d4db"
  license "Apache-2.0"
  def install
    # Upstream archives include Linux/Windows decompilers, but no macOS binary.
    cpp = "Ghidra/Features/Decompiler/src/decompile/cpp"
    cd cpp do
      system "make", "-j2", "ghidra_opt", "CXX=clang++ -std=c++11",
             "ARCH_TYPE=-arch arm64", "ADDITIONAL_FLAGS=-mmacosx-version-min=14.0"
    end
    native = Pathname.new("Ghidra/Features/Decompiler/os/mac_arm_64")
    native.mkpath
    native.install Pathname.new(cpp)/"ghidra_opt" => "decompile"
    rm_rf Pathname.new(cpp)/"ghi_opt"
    libexec.install Dir["*"]
    bin.install_symlink libexec/"ghidraRun" => "mak4-ghidra"
    bin.install_symlink libexec/"support/analyzeHeadless" => "mak4-ghidra-headless"
  end
end
