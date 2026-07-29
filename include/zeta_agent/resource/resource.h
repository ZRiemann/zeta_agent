#ifndef ZETA_AGENT_RESOURCE_RESOURCE_H
#define ZETA_AGENT_RESOURCE_RESOURCE_H

#include <cstdint>
#include <string>

namespace z::agent {

/** Identifies the semantic class of an agent-managed resource. */
enum class resource_kind {
  prompt,
  policy,
  skill,
  tool_descriptor,
  knowledge,
  memory,
  session,
  artifact,
};

/** Defines the isolation scope used to resolve one resource. */
struct resource_scope {
  std::string tenant_id;
  std::string user_id;
  std::string workspace_id;
  std::string session_id;
  std::string agent_id;
};

/** Identifies one logical resource independently of its storage location. */
struct resource_id {
  std::string value;
};

/** Identifies one immutable revision of a logical resource. */
struct resource_revision {
  std::uint64_t generation {0};
  std::string content_hash;
};

/** Describes canonical resource metadata without storage-specific types. */
struct resource_descriptor {
  resource_id id;
  resource_kind kind {resource_kind::artifact};
  resource_scope scope;
  resource_revision revision;
  std::string source_uri;
  std::string media_type;
  std::string metadata_json;
};

/** Combines canonical metadata with a normalized resource payload. */
struct resource_record {
  resource_descriptor descriptor;
  std::string content;
};

/** Selects resources for one immutable runtime snapshot. */
struct resource_query {
  resource_scope scope;
  std::string id_prefix;
};

} // namespace z::agent

#endif // ZETA_AGENT_RESOURCE_RESOURCE_H
