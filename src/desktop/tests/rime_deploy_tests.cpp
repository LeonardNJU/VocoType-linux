#include "vocotype/desktop/rime_session.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

int main() {
  auto pattern = (std::filesystem::temp_directory_path() /
                  "vocotype-rime-deploy-XXXXXX").string();
  char *directory = mkdtemp(pattern.data());
  if (!directory)
    return 1;
  const std::filesystem::path root(directory);
  // Isolate logs and deployment workspace from the real user's data.
  setenv("HOME", root.c_str(), 1);
  std::string error;
  const bool ok = vocotype::desktop::deploy_rime_workspace(root / "rime", error);
  const bool deployed = std::filesystem::is_regular_file(root / "rime/build/default.yaml");
  std::filesystem::remove_all(root);
  if (!ok || !deployed) {
    std::cerr << "Rime deployment failed: " << error << '\n';
    return 1;
  }
  return 0;
}
