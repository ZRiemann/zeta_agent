#include <zeta_agent/tool/tool.h>

#include <algorithm>
#include <mutex>
#include <utility>

namespace z::agent {

bool tool_registry::register_tool(std::shared_ptr<tool> value) {
  if (!value || value->specification().name.empty()) {
    return false;
  }

  std::unique_lock lock(mutex_);
  const auto name = value->specification().name;
  return tools_.emplace(name, std::move(value)).second;
}

std::shared_ptr<tool> tool_registry::find(std::string_view name) const {
  std::shared_lock lock(mutex_);
  const auto iter = tools_.find(std::string(name));
  return iter == tools_.end() ? nullptr : iter->second;
}

std::vector<tool_specification> tool_registry::specifications() const {
  std::shared_lock lock(mutex_);
  std::vector<tool_specification> result;
  result.reserve(tools_.size());
  for (const auto &[name, value] : tools_) {
    static_cast<void>(name);
    result.push_back(value->specification());
  }
  std::sort(result.begin(), result.end(), [](const auto &left, const auto &right) {
    return left.name < right.name;
  });
  return result;
}

} // namespace z::agent
