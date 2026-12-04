-- ============================================================
--  实验三：医院诊疗信息管理系统 数据库脚本（SQLite）
--  与程序首次运行时自动建表的结构保持一致
-- ============================================================

PRAGMA foreign_keys = ON;

-- 系统用户（登录使用）
CREATE TABLE IF NOT EXISTS "User" (
    ID       INTEGER PRIMARY KEY AUTOINCREMENT,
    FULLNAME TEXT(20) NOT NULL,
    USERNAME TEXT(20) NOT NULL UNIQUE,
    PASSWORD TEXT(64) NOT NULL          -- SHA-256 摘要
);

-- 科室
CREATE TABLE IF NOT EXISTS Department (
    ID   INTEGER PRIMARY KEY AUTOINCREMENT,
    NAME TEXT(30) NOT NULL UNIQUE
);

-- 医生（科室外键）
CREATE TABLE IF NOT EXISTS Doctor (
    ID            INTEGER PRIMARY KEY AUTOINCREMENT,
    EMPLOYEENO    TEXT(20) NOT NULL UNIQUE,
    NAME          TEXT(20) NOT NULL,
    DEPARTMENT_ID INTEGER NOT NULL REFERENCES Department(ID)
);

-- 患者
CREATE TABLE IF NOT EXISTS Patient (
    ID               INTEGER PRIMARY KEY AUTOINCREMENT,
    ID_CARD          TEXT(18) NOT NULL UNIQUE,
    NAME             TEXT(20) NOT NULL,
    SEX              INTEGER NOT NULL DEFAULT 0,   -- 0 女 / 1 男
    DOB              TEXT(10) NOT NULL,
    HEIGHT           REAL NOT NULL DEFAULT 0,
    WEIGHT           REAL NOT NULL DEFAULT 0,
    MOBILEPHONE      TEXT(11),
    AGE              INTEGER NOT NULL DEFAULT 0,
    CREATEDTIMESTAMP TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
);

-- 操作记录
CREATE TABLE IF NOT EXISTS History (
    ID        INTEGER PRIMARY KEY AUTOINCREMENT,
    USER_ID   INTEGER REFERENCES "User"(ID),
    EVENT     TEXT(100) NOT NULL,
    TIMESTAMP TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
);

CREATE INDEX IF NOT EXISTS idx_patient_name ON Patient(NAME);
CREATE INDEX IF NOT EXISTS idx_history_time ON History(TIMESTAMP);
