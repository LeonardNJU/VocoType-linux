#pragma once

#include <glib.h>
#include <functional>
#include <utility>

namespace vocotype::desktop {

// All operations, including destruction, run on the IBus GLib main thread.
// A new notice or ordinary status must cancel any previous timeout.
class IBusNoticeTimer {
public:
  static constexpr guint duration_ms = 2000;
  IBusNoticeTimer() = default;
  IBusNoticeTimer(const IBusNoticeTimer &) = delete;
  IBusNoticeTimer &operator=(const IBusNoticeTimer &) = delete;
  ~IBusNoticeTimer() { cancel(); }

  void cancel() {
    g_clear_handle_id(&source_, g_source_remove);
    callback_ = {};
  }

  void start(std::function<void()> callback, guint delay_ms = duration_ms) {
    cancel();
    callback_ = std::move(callback);
    source_ = g_timeout_add(
        delay_ms,
        [](gpointer data) -> gboolean {
          auto *self = static_cast<IBusNoticeTimer *>(data);
          self->source_ = 0;
          auto callback = std::move(self->callback_);
          if (callback)
            callback();
          return G_SOURCE_REMOVE;
        },
        this);
  }

private:
  guint source_ = 0;
  std::function<void()> callback_;
};

} // namespace vocotype::desktop
