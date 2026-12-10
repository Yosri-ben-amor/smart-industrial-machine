
import json
import os
from datetime import datetime
from contextlib import asynccontextmanager

import paho.mqtt.client as mqtt

from fastapi import FastAPI, Query
from fastapi.middleware.cors import CORSMiddleware

from backend.database import (
    initialize_database,
    save_measurement,
    get_measurements,
    save_alert,
    get_alerts,
    get_statistics,
)


# =====================================
# 1. MQTT CONFIGURATION
# =====================================

MQTT_BROKER = "10.201.171.65"
MQTT_PORT = 1883

MQTT_USERNAME = os.getenv("MQTT_USERNAME", "esp32")
MQTT_PASSWORD = os.getenv("MQTT_PASSWORD")

MQTT_TOPIC = "smart-machine/sensors"

mqtt_client = None
latest_measurement = None


# =====================================
# 2. MQTT CONNECTION
# =====================================

def on_connect(client, userdata, flags, reason_code, properties):

    print("\n========== MQTT CONNECTION ==========")
    print("Connection result:", reason_code)

    if reason_code == 0:

        print("MQTT connected successfully!")

        result, mid = client.subscribe(MQTT_TOPIC)

        print("Subscribe result:", result)
        print("Subscribe MID:", mid)
        print("Subscribed to:", MQTT_TOPIC)

    else:

        print("MQTT connection failed:", reason_code)

    print("=====================================\n")


# =====================================
# 3. RECEIVE ESP32 DATA
# =====================================

def on_message(client, userdata, message):

    global latest_measurement

    print("\n========== MQTT MESSAGE RECEIVED ==========")
    print("Topic:", message.topic)

    try:

        # Decode MQTT message
        payload = message.payload.decode("utf-8")

        print("Raw payload:", payload)

        # Convert JSON to Python dictionary
        sensor_data = json.loads(payload)

        # ------------------------------
        # READ SENSOR DATA
        # ------------------------------

        temperature = sensor_data.get("temperature")

        vibration_rms = sensor_data.get(
            "vibration_rms_counts"
        )

        current_value = sensor_data.get("current")

        rpm_value = sensor_data.get("rpm")

        # ------------------------------
        # READ MACHINE STATUS
        # ------------------------------

        esp32_status = sensor_data.get(
            "alert_active", "UNKNOWN"
        )

        if esp32_status == "ALERT":

            machine_status = "WARNING"

        elif esp32_status == "NORMAL":

            machine_status = "NORMAL"

        else:

            machine_status = "UNKNOWN"

        # ------------------------------
        # PREPARE MEASUREMENT
        # ------------------------------

        data = {

            "timestamp": datetime.now().isoformat(
                timespec="seconds"
            ),

            "temperature": temperature,

            "vibration": vibration_rms,

            "current": current_value,

            "rpm": rpm_value,

            "accel_x_raw": None,
            "accel_y_raw": None,
            "accel_z_raw": None,

            "voltage_x": None,
            "voltage_y": None,
            "voltage_z": None,

            "status": machine_status,

            "data_source": "MQTT"
        }

        # ------------------------------
        # SAVE MEASUREMENT IN SQLITE
        # ------------------------------

        save_measurement(data)

        print("Measurement saved successfully!")

        # ------------------------------
        # SAVE VIBRATION ALERT
        # ------------------------------

        if sensor_data.get("alert_event") is True:

            variation = sensor_data.get(
                "variation_percent", 0
            )

            save_alert(
                data["timestamp"],
                "WARNING",
                (
                    "Vibration anormale détectée ! "
                    f"RMS = {vibration_rms} counts, "
                    f"augmentation = {variation:.1f}%"
                )
            )

            print("!!! VIBRATION ALERT SAVED !!!")

        # ------------------------------
        # UPDATE LATEST MEASUREMENT
        # ------------------------------

        latest_measurement = data

        # ------------------------------
        # DISPLAY RECEIVED DATA
        # ------------------------------

        print("------------------------------------------")

        print("Temperature:", temperature, "°C")

        print(
            "Vibration RMS:",
            vibration_rms,
            "counts"
        )

        print("Current:", current_value, "A")

        print("RPM:", rpm_value, "tr/min")

        print(
            "Variation:",
            sensor_data.get("variation_percent"),
            "%"
        )

        print("Machine status:", machine_status)

        print("Timestamp:", data["timestamp"])

        print("------------------------------------------")

    except json.JSONDecodeError:

        print("ERROR: Invalid JSON received from MQTT")

    except Exception as error:

        print("ERROR PROCESSING MQTT MESSAGE:", error)

    print("===========================================\n")


# =====================================
# 4. START MQTT CLIENT
# =====================================

def start_mqtt():

    global mqtt_client

    if not MQTT_PASSWORD:

        print("ERROR: MQTT_PASSWORD is not configured.")
        return

    mqtt_client = mqtt.Client(
        mqtt.CallbackAPIVersion.VERSION2,
        client_id="smart_machine_backend"
    )

    mqtt_client.username_pw_set(
        MQTT_USERNAME,
        MQTT_PASSWORD
    )

    # MQTT callbacks
    mqtt_client.on_connect = on_connect
    mqtt_client.on_message = on_message

    # Enable MQTT debug logs
    mqtt_client.enable_logger()

    # Automatic reconnection
    mqtt_client.reconnect_delay_set(
        min_delay=1,
        max_delay=30
    )

    try:

        mqtt_client.connect_async(
            MQTT_BROKER,
            MQTT_PORT,
            keepalive=60
        )

        mqtt_client.loop_start()

        print("MQTT client started.")
        print("Broker:", MQTT_BROKER)
        print("Port:", MQTT_PORT)
        print("Topic:", MQTT_TOPIC)

    except Exception as error:

        print("MQTT START ERROR:", error)


# =====================================
# 5. STOP MQTT CLIENT
# =====================================

def stop_mqtt():

    global mqtt_client

    if mqtt_client is not None:

        mqtt_client.loop_stop()
        mqtt_client.disconnect()

        mqtt_client = None

        print("MQTT client stopped.")


# =====================================
# 6. FASTAPI LIFESPAN
# =====================================

@asynccontextmanager
async def lifespan(app: FastAPI):

    initialize_database()

    print("Database initialized.")

    start_mqtt()

    yield

    stop_mqtt()


# =====================================
# 7. FASTAPI APPLICATION
# =====================================

app = FastAPI(
    title="Smart Industrial Machine API",
    description="Real-time machine monitoring using MQTT",
    lifespan=lifespan,
)


# =====================================
# 8. CORS CONFIGURATION
# =====================================

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)


# =====================================
# 9. HOME ENDPOINT
# =====================================

@app.get("/")
def home():

    return {
        "message": "Smart Industrial Machine API is running",
        "mqtt_broker": MQTT_BROKER,
        "mqtt_topic": MQTT_TOPIC
    }


# =====================================
# 10. CURRENT MACHINE DATA
# =====================================

@app.get("/api/machine")
def get_machine_data():

    measurements = get_measurements(1)

    if measurements:
        return measurements[-1]

    return None


# =====================================
# 11. MEASUREMENTS HISTORY
# =====================================

@app.get("/api/measurements")
def read_measurements(
    limit: int = Query(default=100, ge=1, le=1000)
):

    return get_measurements(limit)


# =====================================
# 12. ALERTS
# =====================================

@app.get("/api/alerts")
def read_alerts(
    limit: int = Query(default=100, ge=1, le=1000)
):

    return get_alerts(limit)


# =====================================
# 13. STATISTICS
# =====================================

@app.get("/api/statistics")
def read_statistics():

    return get_statistics()


# =====================================
# 14. RUN APPLICATION
# =====================================

if __name__ == "__main__":

    import uvicorn

    uvicorn.run(
        "backend.main:app",
        host="127.0.0.1",
        port=8000,
        reload=True,
    )
