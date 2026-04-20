import paho.mqtt.client as mqtt
from datetime import datetime
import time

MQTT_TOPIC = "iot/assignment/nodeB/average"
MQTT_BROKER = "127.0.0.1"

# Variabili per le statistiche
last_receive_time = 0
total_bytes_received = 0
messages_count = 0

def on_connect(client, userdata, flags, rc, properties=None): # Compatibilità v1 e v2
    print(f"[EDGE SERVER] Connesso al Broker Locale. In ascolto su: {MQTT_TOPIC}...\n")
    client.subscribe(MQTT_TOPIC)

def on_message(client, userdata, msg):
    global last_receive_time, total_bytes_received, messages_count
    
    current_time = time.time()
    payload_str = msg.payload.decode("utf-8")
    bytes_size = len(msg.payload)
    
    # Aggiorniamo i contatori di Data Volume
    total_bytes_received += bytes_size
    messages_count += 1
    
    # Calcoliamo la Latenza Jitter (Tempo tra i messaggi vs 5s ideali)
    if last_receive_time != 0:
        time_diff = current_time - last_receive_time
        jitter = time_diff - 5.0  # Differenza dai 5 secondi perfetti
    else:
        time_diff = 5.0
        jitter = 0.0

    last_receive_time = current_time
    now_str = datetime.now().strftime("%H:%M:%S.%f")[:-3]
    
    print(f"[{now_str}] 📥 Dato: {payload_str} | Volume Msg: {bytes_size} B | Rete Jitter: {jitter:+.3f} sec | Vol. Totale: {total_bytes_received} B")

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2) # Evita i warning di deprecation
client.on_connect = on_connect
client.on_message = on_message

try:
    print("--- SERVER STATISTICHE E2E AVVIATO ---")
    client.connect(MQTT_BROKER, 1883, 60)
    client.loop_forever()
except KeyboardInterrupt:
    print("\nSpegnimento Server...")
    client.disconnect()