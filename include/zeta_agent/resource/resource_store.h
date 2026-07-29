#ifndef ZETA_AGENT_RESOURCE_RESOURCE_STORE_H
#define ZETA_AGENT_RESOURCE_RESOURCE_STORE_H

#include <optional>
#include <vector>

#include <zeta_agent/resource/resource.h>

namespace z::agent {

/** Persists canonical resources behind a storage-neutral boundary. */
class resource_store {
public:
  virtual ~resource_store() = default;

  /** Returns one matching resource or std::nullopt when it does not exist. */
  virtual std::optional<resource_record> get(
      const resource_id &id, const resource_scope &scope) const = 0;

  /** Returns a stable snapshot matching the supplied query. */
  virtual std::vector<resource_record> list(
      const resource_query &query) const = 0;

  /** Stores a new immutable revision or throws on persistence failure. */
  virtual void put(resource_record record) = 0;
};

} // namespace z::agent

#endif // ZETA_AGENT_RESOURCE_RESOURCE_STORE_H
