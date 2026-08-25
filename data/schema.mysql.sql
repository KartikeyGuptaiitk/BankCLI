-- MySQL schema for Banker project
CREATE TABLE IF NOT EXISTS customers (
  id BIGINT PRIMARY KEY,
  name VARCHAR(255) NOT NULL,
  pin_hash VARCHAR(64) NOT NULL
);

CREATE TABLE IF NOT EXISTS accounts (
  id BIGINT PRIMARY KEY,
  customer_id BIGINT NOT NULL,
  balance DOUBLE NOT NULL,
  type TINYINT NOT NULL, -- 0 savings, 1 current
  approved TINYINT NOT NULL,
  param DOUBLE NOT NULL, -- interest or overdraft
  FOREIGN KEY (customer_id) REFERENCES customers(id)
);

CREATE TABLE IF NOT EXISTS transactions (
  id BIGINT PRIMARY KEY,
  source_id BIGINT NOT NULL,
  dest_id BIGINT NOT NULL,
  amount DOUBLE NOT NULL,
  type TINYINT NOT NULL,
  ts BIGINT NOT NULL,
  note VARCHAR(255) NOT NULL
);

CREATE TABLE IF NOT EXISTS id_counters (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  kind VARCHAR(32) NOT NULL
);

CREATE TABLE IF NOT EXISTS meta (
  id INT PRIMARY KEY,
  rate DOUBLE NOT NULL
);

INSERT INTO meta (id, rate) VALUES (1, 0.02)
ON DUPLICATE KEY UPDATE rate=VALUES(rate);
