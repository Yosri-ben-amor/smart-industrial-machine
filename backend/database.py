
import sqlite3
from pathlib import Path
from contextlib import closing

BASE_DIR = Path(__file__).resolve().parent
DB_PATH = BASE_DIR / "machine_data.db"


def get_connection():
    connection = sqlite3.connect(DB_PATH)
    connection.row_factory = sqlite3.Row
    return connection


def initialize_database():
    with closing(get_connection()) as connection:

        # Alerts table
        connection.execute("""
            CREATE TABLE IF NOT EXISTS alerts (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                timestamp TEXT NOT NULL,
                status TEXT NOT NULL,
                message TEXT NOT NULL
            )
        """)

        # Check whether measurements table exists
        table = connection.execute("""
            SELECT name FROM sqlite_master
            WHERE type='table' AND name='measurements'
        """).fetchone()

        if not table:
            create_measurements_table(connection)

        else:
            columns = {
                row["name"]
                for row in connection.execute(
                    "PRAGMA table_info(measurements)"
                ).fetchall()
            }

            # Migrate the old database only once
            if "accel_x_raw" not in columns:
                connection.execute("""
                    ALTER TABLE measurements
                    RENAME TO measurements_old
                """)

                create_measurements_table(connection)

                connection.execute("""
                    INSERT INTO measurements (
                        id, timestamp, temperature, vibration,
                        current, rpm, status, data_source
                    )
                    SELECT
                        id, timestamp, temperature, vibration,
                        current, rpm, status, 'SIMULATED'
                    FROM measurements_old
                """)

                connection.execute("DROP TABLE measurements_old")

        connection.commit()


def create_measurements_table(connection):
    connection.execute("""
        CREATE TABLE IF NOT EXISTS measurements (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp TEXT NOT NULL,

            temperature REAL,
            vibration REAL,
            current REAL,
            rpm INTEGER,

            accel_x_raw INTEGER,
            accel_y_raw INTEGER,
            accel_z_raw INTEGER,

            voltage_x REAL,
            voltage_y REAL,
            voltage_z REAL,

            status TEXT NOT NULL DEFAULT 'UNKNOWN',
            data_source TEXT DEFAULT 'MQTT'
        )
    """)


def save_measurement(data):
    with closing(get_connection()) as connection:
        connection.execute("""
            INSERT INTO measurements (
                timestamp,
                temperature,
                vibration,
                current,
                rpm,
                accel_x_raw,
                accel_y_raw,
                accel_z_raw,
                voltage_x,
                voltage_y,
                voltage_z,
                status,
                data_source
            )
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        """, (
            data.get("timestamp"),
            data.get("temperature"),
            data.get("vibration"),
            data.get("current"),
            data.get("rpm"),
            data.get("accel_x_raw"),
            data.get("accel_y_raw"),
            data.get("accel_z_raw"),
            data.get("voltage_x"),
            data.get("voltage_y"),
            data.get("voltage_z"),
            data.get("status", "UNKNOWN"),
            data.get("data_source", "MQTT")
        ))

        connection.commit()


def get_measurements(limit=100):
    with closing(get_connection()) as connection:
        rows = connection.execute("""
            SELECT *
            FROM measurements
            ORDER BY id DESC
            LIMIT ?
        """, (limit,)).fetchall()

        return [dict(row) for row in reversed(rows)]


def save_alert(timestamp, status, message):
    with closing(get_connection()) as connection:
        connection.execute("""
            INSERT INTO alerts (timestamp, status, message)
            VALUES (?, ?, ?)
        """, (timestamp, status, message))

        connection.commit()


def get_alerts(limit=100):
    with closing(get_connection()) as connection:
        rows = connection.execute("""
            SELECT *
            FROM alerts
            ORDER BY id DESC
            LIMIT ?
        """, (limit,)).fetchall()

        return [dict(row) for row in rows]


def get_statistics():
    with closing(get_connection()) as connection:

        total_measurements = connection.execute("""
            SELECT COUNT(*) FROM measurements
        """).fetchone()[0]

        total_alerts = connection.execute("""
            SELECT COUNT(*) FROM alerts
        """).fetchone()[0]

        current_status = connection.execute("""
            SELECT status
            FROM measurements
            ORDER BY id DESC
            LIMIT 1
        """).fetchone()

        last_alert = connection.execute("""
            SELECT *
            FROM alerts
            ORDER BY id DESC
            LIMIT 1
        """).fetchone()

        return {
            "total_measurements": total_measurements,
            "total_alerts": total_alerts,
            "current_status": (
                current_status["status"] if current_status else None
            ),
            "last_alert": dict(last_alert) if last_alert else None
        }
