#pragma once

#include "controlcore/api/postgres_configuration_repository.hpp"

#include <libpq-fe.h>

#include <string>
#include <vector>

namespace controlcore_test {

// Real libpq session used only by the isolated PostgreSQL integration test.
class LibpqSession final : public controlcore::api::PostgresSession {
public:
    explicit LibpqSession(const std::string& conninfo) : conninfo_(conninfo) {
        connect();
    }
    ~LibpqSession() override { disconnect(); }

    bool connect() {
        disconnect();
        conn_ = PQconnectdb(conninfo_.c_str());
        return conn_ != nullptr && PQstatus(conn_) == CONNECTION_OK;
    }
    void disconnect() {
        if (conn_ != nullptr) {
            PQfinish(conn_);
            conn_ = nullptr;
        }
    }
    bool reconnect() { return connect(); }

    [[nodiscard]] bool ping() override {
        if (conn_ == nullptr || PQstatus(conn_) != CONNECTION_OK) return false;
        PGresult* result = PQexec(conn_, "SELECT 1");
        const bool ok = result != nullptr &&
                        PQresultStatus(result) == PGRES_TUPLES_OK;
        if (result != nullptr) PQclear(result);
        return ok;
    }

    bool begin() override { return command("BEGIN"); }
    bool commit() override { return command("COMMIT"); }
    void rollback() override { (void)command("ROLLBACK"); }

    bool execute(const std::string& sql,
                 const std::vector<std::string>& parameters) override {
        if (conn_ == nullptr) return false;
        std::vector<const char*> values;
        values.reserve(parameters.size());
        for (const std::string& value : parameters) values.push_back(value.c_str());
        PGresult* result = PQexecParams(
            conn_, sql.c_str(), static_cast<int>(values.size()), nullptr,
            values.data(), nullptr, nullptr, 0);
        const bool ok =
            result != nullptr &&
            (PQresultStatus(result) == PGRES_COMMAND_OK ||
             PQresultStatus(result) == PGRES_TUPLES_OK);
        if (result != nullptr) PQclear(result);
        return ok;
    }

    bool query_latest_configuration(std::string& payload) override {
        if (conn_ == nullptr) return false;
        PGresult* result = PQexec(
            conn_,
            "SELECT payload FROM config_version ORDER BY version DESC LIMIT 1");
        bool ok = false;
        if (result != nullptr && PQresultStatus(result) == PGRES_TUPLES_OK &&
            PQntuples(result) == 1 && !PQgetisnull(result, 0, 0)) {
            payload = PQgetvalue(result, 0, 0);
            ok = true;
        }
        if (result != nullptr) PQclear(result);
        return ok;
    }

    bool schema(const std::string& sql) { return command(sql); }

    bool command(const std::string& sql) {
        if (conn_ == nullptr) return false;
        PGresult* result = PQexec(conn_, sql.c_str());
        const bool ok = result != nullptr &&
                        (PQresultStatus(result) == PGRES_COMMAND_OK ||
                         PQresultStatus(result) == PGRES_TUPLES_OK);
        if (result != nullptr) PQclear(result);
        return ok;
    }

    bool query(const std::string& sql,
               std::vector<std::vector<std::string>>& rows) {
        rows.clear();
        if (conn_ == nullptr) return false;
        PGresult* result = PQexec(conn_, sql.c_str());
        if (result == nullptr || PQresultStatus(result) != PGRES_TUPLES_OK) {
            if (result != nullptr) PQclear(result);
            return false;
        }
        const int columns = PQnfields(result);
        for (int row = 0; row < PQntuples(result); ++row) {
            std::vector<std::string> values;
            values.reserve(static_cast<std::size_t>(columns));
            for (int column = 0; column < columns; ++column) {
                values.emplace_back(PQgetisnull(result, row, column)
                                        ? ""
                                        : PQgetvalue(result, row, column));
            }
            rows.push_back(std::move(values));
        }
        PQclear(result);
        return true;
    }

    [[nodiscard]] bool connected() const noexcept { return conn_ != nullptr; }

private:
    std::string conninfo_;
    PGconn* conn_ = nullptr;
};

}  // namespace controlcore_test
