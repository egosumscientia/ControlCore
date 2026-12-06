#pragma once

#include <string>
#include <vector>

namespace controlcore::api {

// API-owned PostgreSQL session. The production API supplies a libpq/psycopg
// implementation; the core never includes or links a database client.
class PostgresSession {
public:
    virtual ~PostgresSession() = default;
    [[nodiscard]] virtual bool ping() = 0;
    virtual bool begin() = 0;
    virtual bool execute(const std::string& sql,
                         const std::vector<std::string>& parameters) = 0;
    virtual bool commit() = 0;
    virtual void rollback() = 0;
    virtual bool query_latest_configuration(std::string& payload) = 0;
};

}  // namespace controlcore::api
