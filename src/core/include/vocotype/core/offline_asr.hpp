#pragma once

#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

#include "vocotype/core/config.hpp"
#include "vocotype/core/json_line_worker.hpp"
#include "vocotype/core/text_normalizer.hpp"

namespace vocotype::core {

class OfflineAsrProcess {
public:
  OfflineAsrProcess(OfflineAsrConfig config,
                    NormalizationConfig normalization = {});
  OfflineAsrProcess(const OfflineAsrProcess &) = delete;
  OfflineAsrProcess &operator=(const OfflineAsrProcess &) = delete;

  [[nodiscard]] bool enabled() const noexcept;
  [[nodiscard]] bool ready() noexcept;
  void reap_exited_worker() noexcept;
  [[nodiscard]] Json initialize();
  [[nodiscard]] Json prepare(const Json &request = Json::object());
  [[nodiscard]] Json transcribe(const Json &request);
  [[nodiscard]] std::string normalize_text(const std::string &text);
  [[nodiscard]] std::string format_final_text(std::string text) const;
  [[nodiscard]] std::string
  build_native_hotwords(const std::string &extra = "");

private:
  [[nodiscard]] Json ensure_worker();
  [[nodiscard]] std::filesystem::path resolve_worker_path() const;
  [[nodiscard]] std::filesystem::path resolve_model_dir(
      const std::string &environment_name, const std::string &configured_dir,
      const std::string &model_name, const std::string &label) const;
  [[nodiscard]] std::vector<std::string> worker_arguments() const;

  OfflineAsrConfig config_;
  NormalizationConfig normalization_;
  std::mutex request_mutex_;
  TextNormalizer normalizer_;
  JsonLineWorker worker_;
};

} // namespace vocotype::core
