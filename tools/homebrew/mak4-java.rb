# Pinned upstream Temurin archive; no global Java selection changes.
class Mak4Java < Formula
  desc "Temurin Java for mak4 binary research"
  homepage "https://adoptium.net"
  url "https://github.com/adoptium/temurin25-binaries/releases/download/jdk-25.0.4.1%2B1/OpenJDK25U-jdk_aarch64_mac_hotspot_25.0.4.1_1.tar.gz"
  version "25.0.4.1"
  sha256 "61979887f7506a24a57439ff99adb8b3a7fc89977d9cfe3b8984f58a981b7b9d"
  license "GPL-2.0-with-classpath-exception"
  def install
    libexec.install Dir["*"]
  end
end
