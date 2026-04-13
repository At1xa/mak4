# Official binary for the local REA workflow; preserves the system Node selection.
class Mak4ResearchNode < Formula
  desc "Pinned Node.js runtime for mak4 reverse engineering"
  homepage "https://nodejs.org"
  url "https://nodejs.org/dist/v24.18.0/node-v24.18.0-darwin-arm64.tar.xz"
  version "24.18.0"
  sha256 "4477b9f78efb77744cf5eb57a0e9594dba66466b38b4e93fa9f35cb907a095a6"
  license "MIT"
  keg_only "research runtime selected explicitly by mak4"
  depends_on arch: :arm64
  def install
    libexec.install Dir["*"]
  end
end
