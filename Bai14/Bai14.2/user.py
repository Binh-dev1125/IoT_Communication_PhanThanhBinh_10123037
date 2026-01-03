import paho.mqtt.client as mqtt
import json
import time

client = mqtt.Client() # Use CallbackAPIVERSION_2 if using paho-mqtt 2.0
client.connect("test.mosquitto.org", 1883)
client.loop_start()

# Generate FRESH data with current time
data = {
    "cmd": "OPEN",
    "time": int(time.time()) 
}

json_payload = json.dumps(data)
print(f"User sending valid command: {json_payload}")

client.publish("home/door/control", json_payload)
time.sleep(2)
client.loop_stop()