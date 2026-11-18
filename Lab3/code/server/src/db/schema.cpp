#include "ledger/db/schema.h"

namespace ledger {
namespace {

constexpr const char* kSchema = R"SQL(
CREATE TABLE IF NOT EXISTS users (
  id              INTEGER PRIMARY KEY,
  username        TEXT NOT NULL UNIQUE,
  email           TEXT NOT NULL UNIQUE,
  password_hash   TEXT NOT NULL,
  email_verified  INTEGER NOT NULL DEFAULT 0,
  created_at      INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS sessions (
  token           TEXT PRIMARY KEY,
  user_id         INTEGER NOT NULL REFERENCES users(id),
  last_active_at  INTEGER NOT NULL,
  expires_at      INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_sessions_user ON sessions(user_id);

CREATE TABLE IF NOT EXISTS verification_codes (
  id              INTEGER PRIMARY KEY,
  email           TEXT NOT NULL,
  code_hash       TEXT NOT NULL,
  purpose         TEXT NOT NULL,
  expires_at      INTEGER NOT NULL,
  used_at         INTEGER,
  created_at      INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_codes_email ON verification_codes(email, purpose, created_at);

CREATE TABLE IF NOT EXISTS ledgers (
  id              INTEGER PRIMARY KEY,
  name            TEXT NOT NULL,
  created_by      INTEGER NOT NULL REFERENCES users(id),
  created_at      INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS memberships (
  id              INTEGER PRIMARY KEY,
  ledger_id       INTEGER NOT NULL REFERENCES ledgers(id),
  user_id         INTEGER NOT NULL REFERENCES users(id),
  roles           TEXT NOT NULL,
  status          TEXT NOT NULL CHECK (status IN ('ACTIVE', 'LEFT', 'REMOVED')),
  joined_at       INTEGER NOT NULL
);
CREATE UNIQUE INDEX IF NOT EXISTS uk_membership ON memberships(ledger_id, user_id);
CREATE INDEX IF NOT EXISTS idx_membership_user ON memberships(user_id, status);

CREATE TABLE IF NOT EXISTS invitations (
  id              INTEGER PRIMARY KEY,
  ledger_id       INTEGER NOT NULL REFERENCES ledgers(id),
  code            TEXT NOT NULL UNIQUE,
  created_by      INTEGER NOT NULL REFERENCES memberships(id),
  expires_at      INTEGER NOT NULL,
  status          TEXT NOT NULL CHECK (status IN ('UNUSED', 'USED', 'REVOKED', 'EXPIRED')),
  used_by         INTEGER REFERENCES memberships(id),
  used_at         INTEGER,
  created_at      INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_invitation_ledger ON invitations(ledger_id, status);

CREATE TABLE IF NOT EXISTS categories (
  id              INTEGER PRIMARY KEY,
  ledger_id       INTEGER NOT NULL REFERENCES ledgers(id),
  name            TEXT NOT NULL,
  type            TEXT NOT NULL CHECK (type IN ('INCOME', 'EXPENSE'))
);
CREATE UNIQUE INDEX IF NOT EXISTS uk_category ON categories(ledger_id, name, type);

CREATE TABLE IF NOT EXISTS entries (
  id                 INTEGER PRIMARY KEY,
  ledger_id          INTEGER NOT NULL REFERENCES ledgers(id),
  type               TEXT NOT NULL CHECK (type IN ('INCOME', 'EXPENSE')),
  category_id        INTEGER NOT NULL,
  amount_cents       INTEGER NOT NULL CHECK (amount_cents > 0),
  business_date      TEXT NOT NULL,
  payer_id           INTEGER NOT NULL REFERENCES memberships(id),
  submitter_id       INTEGER NOT NULL REFERENCES memberships(id),
  split_mode         TEXT NOT NULL CHECK (split_mode IN ('AVERAGE', 'CUSTOM')),
  status             TEXT NOT NULL CHECK (status IN
                       ('PENDING', 'APPROVED', 'REJECTED', 'WITHDRAWN', 'CORRECTED', 'VOIDED')),
  request_key        TEXT NOT NULL,
  version            INTEGER NOT NULL DEFAULT 1,
  note               TEXT NOT NULL DEFAULT '',
  reviewer_id        INTEGER REFERENCES memberships(id),
  reviewed_at        INTEGER,
  reject_reason      TEXT NOT NULL DEFAULT '',
  void_reason        TEXT NOT NULL DEFAULT '',
  voided_by          INTEGER REFERENCES memberships(id),
  voided_at          INTEGER,
  original_entry_id  INTEGER,
  correction_id      INTEGER,
  created_at         INTEGER NOT NULL,
  updated_at         INTEGER NOT NULL
);
CREATE UNIQUE INDEX IF NOT EXISTS uk_entry_request ON entries(ledger_id, request_key);
CREATE INDEX IF NOT EXISTS idx_entry_ledger_date ON entries(ledger_id, business_date DESC, created_at DESC);
CREATE INDEX IF NOT EXISTS idx_entry_status ON entries(ledger_id, status);
CREATE INDEX IF NOT EXISTS idx_entry_submitter ON entries(submitter_id);

CREATE TABLE IF NOT EXISTS entry_shares (
  id              INTEGER PRIMARY KEY,
  entry_id        INTEGER NOT NULL REFERENCES entries(id),
  membership_id   INTEGER NOT NULL REFERENCES memberships(id),
  amount_cents    INTEGER NOT NULL CHECK (amount_cents >= 0)
);
CREATE UNIQUE INDEX IF NOT EXISTS uk_entry_share ON entry_shares(entry_id, membership_id);
CREATE INDEX IF NOT EXISTS idx_share_membership ON entry_shares(membership_id);

CREATE TABLE IF NOT EXISTS corrections (
  id                    INTEGER PRIMARY KEY,
  original_entry_id     INTEGER NOT NULL REFERENCES entries(id),
  replacement_entry_id  INTEGER REFERENCES entries(id),
  reason                TEXT NOT NULL,
  status                TEXT NOT NULL CHECK (status IN ('PENDING', 'APPROVED', 'REJECTED')),
  requested_by          INTEGER NOT NULL REFERENCES memberships(id),
  requested_at          INTEGER NOT NULL,
  reviewed_by           INTEGER REFERENCES memberships(id),
  reviewed_at           INTEGER,
  payload               TEXT NOT NULL DEFAULT '',
  reject_reason         TEXT NOT NULL DEFAULT ''
);
CREATE UNIQUE INDEX IF NOT EXISTS uk_correction_pending
  ON corrections(original_entry_id) WHERE status = 'PENDING';

CREATE TABLE IF NOT EXISTS budgets (
  id              INTEGER PRIMARY KEY,
  ledger_id       INTEGER NOT NULL REFERENCES ledgers(id),
  month           TEXT NOT NULL,
  category_id     INTEGER NOT NULL DEFAULT 0,
  amount_cents    INTEGER NOT NULL CHECK (amount_cents > 0),
  created_by      INTEGER NOT NULL REFERENCES memberships(id),
  created_at      INTEGER NOT NULL
);
CREATE UNIQUE INDEX IF NOT EXISTS uk_budget ON budgets(ledger_id, month, category_id);

CREATE TABLE IF NOT EXISTS settlements (
  id              INTEGER PRIMARY KEY,
  ledger_id       INTEGER NOT NULL REFERENCES ledgers(id),
  period_start    TEXT NOT NULL,
  period_end      TEXT NOT NULL,
  status          TEXT NOT NULL DEFAULT 'CONFIRMED',
  created_by      INTEGER NOT NULL REFERENCES memberships(id),
  created_at      INTEGER NOT NULL
);
CREATE UNIQUE INDEX IF NOT EXISTS uk_settlement ON settlements(ledger_id, period_start, period_end);

CREATE TABLE IF NOT EXISTS settlement_lines (
  id              INTEGER PRIMARY KEY,
  settlement_id   INTEGER NOT NULL REFERENCES settlements(id),
  membership_id   INTEGER NOT NULL REFERENCES memberships(id),
  paid_cents      INTEGER NOT NULL,
  share_cents     INTEGER NOT NULL,
  net_cents       INTEGER NOT NULL,
  kind            TEXT NOT NULL CHECK (kind IN ('NORMAL', 'ADJUSTMENT')),
  ref_entry_id    INTEGER
);
CREATE INDEX IF NOT EXISTS idx_line_settlement ON settlement_lines(settlement_id);
CREATE INDEX IF NOT EXISTS idx_line_membership ON settlement_lines(membership_id);

CREATE TABLE IF NOT EXISTS operation_logs (
  id              INTEGER PRIMARY KEY,
  ledger_id       INTEGER NOT NULL REFERENCES ledgers(id),
  actor_id        INTEGER NOT NULL REFERENCES users(id),
  action          TEXT NOT NULL,
  target_type     TEXT NOT NULL,
  target_id       INTEGER NOT NULL,
  result          TEXT NOT NULL,
  detail          TEXT NOT NULL DEFAULT '',
  created_at      INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_log_ledger ON operation_logs(ledger_id, created_at DESC);
CREATE INDEX IF NOT EXISTS idx_log_actor ON operation_logs(actor_id, created_at DESC);

CREATE TABLE IF NOT EXISTS idempotency_keys (
  id              INTEGER PRIMARY KEY,
  ledger_id       INTEGER NOT NULL REFERENCES ledgers(id),
  request_key     TEXT NOT NULL,
  entry_id        INTEGER REFERENCES entries(id),
  created_at      INTEGER NOT NULL
);
CREATE UNIQUE INDEX IF NOT EXISTS uk_idempotency ON idempotency_keys(ledger_id, request_key);
)SQL";

}  // namespace

void initialize_database(Database& db) {
  db.exec("PRAGMA journal_mode = WAL;");
  db.exec("PRAGMA synchronous = NORMAL;");
  db.exec(kSchema);
}

}  // namespace ledger
