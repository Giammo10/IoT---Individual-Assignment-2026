# IoT Edge Computing & Adaptive Sampling System

## 1. Project Overview & Requirements Checklist
This project implements an end-to-end IoT system designed to collect, locally analyze (Edge Computing), and transmit sensor data to both a local Edge Server (via WiFi/MQTT) and a Cloud Server (via LoRaWAN/The Things Network). 

**Assignment Fulfillment Checklist:**
- [x] Identify the maximum sampling frequency of the device
- [x] Compute correctly the max freq of the input signal via FFT
- [x] Compute correctly the optimal freq of the input signal (Adaptive Sampling)
- [x] Compute correctly the aggregate function over a window (Tumbling Window)
- [x] Evaluate correctly the saving in energy (Empirical validation via INA219)
- [x] Evaluate correctly the communication cost & data volume
- [x] Evaluate correctly the end-to-end latency & jitter
- [x] Transmit the result to the edge server via MQTT + WIFI
- [x] Transmit the result to the cloud server via LoRaWAN + TTN

---
<p align="center">
  <img src="./images/setup_hardware.jpeg" width="600" title="Hardware Setup">
</p>

## 2. System Architecture & Hardware Setup
To test the system in a real-world hardware environment, the architecture is not simulated via software. Instead, it relies on a physically separated hardware setup. While the central INA219 measurement circuit is mounted on a breadboard, the microcontrollers are placed off-board and connected via jumper wires, ensuring a strict isolation of power domains:

* **Signal Generator & Power Monitor (Node A - WROOM):** Connected to the PC via USB. This board serves a dual purpose. First, it generates a real analog voltage signal via its DAC pin. Second, it acts as the logic analyzer, reading the INA219 sensor via I2C to stream real-time power metrics of the Heltec directly to the PC's Serial Monitor.
* **Edge/Receiver Node (Node B - Heltec V3):** Battery-powered and completely isolated from the PC. It reads the analog voltage signal from Node A via a physical jumper wire linked to its ADC. It runs FreeRTOS tasks to perform the FFT and aggregation, and handles all radio transmissions (WiFi/MQTT and LoRa/TTN).
* **Power Measurement Circuit:** An INA219 DC Current Sensor, which is the only component mounted directly on the breadboard. The battery's power is routed *through* the INA219's screw terminals directly to Node B. This strict separation of power domains ensures that Node A accurately measures the true energy footprint (current spikes and voltage drops) of the Edge Node, without any USB power interference.
* **Edge Server:** A local machine running a Mosquitto MQTT Broker and a Python listener script.
* **Cloud Server:** The Things Network (TTN) receiving LoRaWAN payloads.
---

## 3. Core Implementation Details

### 3.1 Input Signal Generation
Node A simulates a physical sensor by generating a clean multi-frequency sinusoidal signal. The base configuration outputs:
`S(t) = 2*sin(2*pi*3*t) + 4*sin(2*pi*5*t)`
This signal is continuously outputted via the ESP32's DAC pin, providing a predictable base frequency (`f_max` = 5 Hz) for the Edge Node to discover.

### 3.2 Maximum Sampling Frequency (Hardware Profiling)
To fulfill the requirement of identifying the absolute hardware limits of the device, a dedicated standalone profiling script was executed on the Heltec V3 (available in the `tools/ADC_Hardware_Profiler` folder). 
By running a continuous `analogRead()` loop of 100,000 iterations without OS interruptions, the physical hardware limit of the ESP32-S3 ADC was empirically measured at **~16,499 Hz**.

<p align="center">
  <img src="./images/STEP_1_MISURA_FREQUENZA.png" width="600" title="Hardware Profiling Result">
</p>

**Hardware vs. Software Limits & Jitter Elimination**
Although the hardware is capable of ~16.5 kHz, inserting the sampling process into a concurrent FreeRTOS architecture shifts the bottleneck to the OS scheduler. For our implementation, we selected an initial **Oversampling Frequency of 200 Hz**. 

A naive delay approach would introduce jitter. To guarantee absolute precision, we utilized FreeRTOS's `vTaskDelayUntil()`. This function forces a strict 5 ms execution window (since $1000ms / 200Hz = 5ms$), completely absorbing the ADC conversion time and ensuring a perfect, jitter-free **200 Hz software sampling frequency ($f_s$)**.

**Oversampling Ratio**
Given our signal's maximum frequency ($f_{max} = 5$ Hz), a 200 Hz sampling rate provides an **Oversampling Ratio of 40x** ($200 / 5$). This still massively exceeds the Nyquist limit (which would require only 10 Hz), providing an excellent balance between signal fidelity and CPU efficiency.


*However, for the actual implementation:*
While the hardware can easily reach ~16.5 kHz, inserting the sampling process into a concurrent FreeRTOS architecture shifts the bottleneck to the OS scheduler. Without resorting to Direct Memory Access (DMA), the absolute theoretical software limit is dictated by the FreeRTOS Tick Rate (1 tick = 1 millisecond, i.e., 1000 Hz). 

However, sampling at 1000 Hz is unnecessary for a 5 Hz signal and introduces a severe **Serial I/O bottleneck**. (I simply tried with a thousand, I saw that the Better Serial Plotter doesn't work and I lowered it to 200).

Therefore, the initial "blind" **Oversampling Frequency was deliberately set to 200 Hz**. This guarantees a massive 40x Oversampling Ratio ($200 / 5$), utilizing `vTaskDelayUntil()` to eliminate timing jitter and ensure a strict, stable **5 ms period**, while leaving ample serial bandwidth for real-time visual plotting.

### 3.3 Optimal/Adaptive Sampling via FFT
The system operates in two phases:
1.  **Exploration (Oversampling):** The node samples the signal at 200 Hz to fill a buffer of $N = 1024$ samples. 
    * *Mathematical justification:* Using $N=1024$ samples at $f_s = 200$ Hz yields an extremely fine frequency resolution (bin size) of $\Delta f = \frac{f_s}{N} = \frac{200}{1024} \approx 0.195$ Hz.
2.  **Analysis & Adaptation:** The FFT algorithm identifies the maximum frequency (`f_max`) at **5.08 Hz**. This matches the mathematical expectation perfectly: the 5 Hz peak falls exactly in the 26th bin ($26 \times 0.1953 \text{ Hz} = 5.078 \text{ Hz}$).
3.  **Adaptive State:** Applying the Nyquist-Shannon theorem with a safety margin (`f_adaptive = (f_max * 2.0) + 5.0`), the system dynamically lowers the sampling frequency to **15.16 Hz**.

<p align="center">
  <img src="./images/Max_Frequency_of_input_signal_5.08_Hz.png" width="500" title="FFT Calculation">
</p>

**Visual Fidelity vs. Statistical Integrity:**
When transitioning to the optimal 15.16 Hz frequency, the real-time plot of the raw data visually deteriorates into a jagged waveform. Because the sampling rate is much lower, the serial plotter simply draws straight lines between the sparse data points, as shown below:

<p align="center">
  <img src="./images/Pasted_Graphic_4.jpg" width="700" title="Raw Adaptive Sampling Plot (15.16 Hz)">
</p>

To render a readable visual comparison between the high-frequency and low-frequency states, a Zero-Order Hold (ZOH) algorithm can be applied to the telemetry for visualization purposes (creating a "stepped" graph). 

<p align="center">
  <img src="./images/Pasted_Graphic.jpg" width="700" title="ZOH vs Continuous Plot">
</p>

However, it is crucial to note that this is purely a visual/telemetry artifact. Whether plotted as a jagged line or a ZOH step-graph, the underlying sparse data perfectly encapsulates the necessary statistical information. Putting the high-frequency sampling to "sleep" massively reduces power consumption while fully preserving the integrity of the data for the Tumbling Window aggregation.

### 3.4 Aggregation (Tumbling Window)
Instead of streaming raw data, the Edge Node processes data locally. It buffers the incoming samples over a strict **5-second Tumbling Window**. Once the window closes, it calculates the arithmetic average of the signal and prepares a single, lightweight payload.

**Runtime Adaptation Log Analysis:**
The system's logs provide empirical proof of the runtime adaptation without any interruption:
* **Window 1 (200 Hz):** Collects 1001 samples ($200 \text{ Hz} \times 5 \text{ s} \approx 1000$).
* **Window 2 (Transition Phase):** Collects 99 samples. The window started at 200 Hz, the FFT was computed, the frequency shifted, and the window closed at 15.16 Hz.
* **Window 3+ (Adaptive at 15.16 Hz):** Collects exactly 78 samples ($15.16 \text{ Hz} \times 5 \text{ s} = 75.8$, plus the FreeRTOS tick rounding offset). 

*The Ultimate Proof:* Across all these radical changes in sampling rate, the **Calculated Average** remains incredibly stable (fluctuating tightly around ~1920). This proves that the under-sampling did not destroy the statistical information of the signal.

<p align="center">
  <img src="./images/Hampel_Filter_OFF.png" width="500" title="Tumbling Window Logs">
</p>

---

## 4. Communication Layers

### 4.1 Edge Server (WiFi + MQTT)
The aggregated value is published to a local Mosquitto broker under the topic `iot/assignment/nodeB/average`. The Heltec node maintains an active WiFi connection to ensure minimal latency for local real-time monitoring.

### 4.2 Cloud Server (LoRaWAN + TTN)
Simultaneously, the aggregated value is transmitted via the SX1262 LoRa chip to TTN using OTAA. A custom Javascript Payload Formatter is deployed on TTN to decode the hex payload (e.g., `31 38 39 33 2E 36 35`) back into the human-readable float value (e.g., `1893.65`).

---

## 5. Performance Evaluation

### 5.1 Energy Savings (Empirical Validation via INA219)
The energy consumption was physically measured using an INA219 sensor. The introduction of Adaptive Sampling yields massive energy savings, primarily due to CPU duty cycling.

* **Oversampling State (200 Hz / 1000 Hz):** The system draws a continuous **~131 mA (480 mW)**. The CPU is heavily utilized.
* **Adaptive State (15.16 Hz):** The power draw plummets to **~58 mA (220 mW)**. 

**Why not Deep Sleep? (Addressing Sleeping Policy Latencies):**
At 15.16 Hz, the interval between samples is ~65 ms. The ESP32's boot latency to wake from Deep Sleep and restore memory is >100 ms. Therefore, a Deep Sleep policy is physically incompatible with this frequency. Instead, our implementation relies on FreeRTOS's `vTaskDelayUntil`, placing the CPU in the *Idle Task* between samples, achieving a >50% reduction in instantaneous power consumption without suffering from boot latencies.

*[INSERIRE SCREENSHOT INA219 OVERSAMPLING VS ADAPTIVE QUI]*

### 5.2 Data Volume & Network Overhead
By implementing Edge Computing (Tumbling Window) and Adaptive Sampling, the network bandwidth usage is slashed at two levels, visibly confirmed by Python server logs and TTN packet captures:
1.  **Sampling Reduction:** Dropping to 15.16 Hz drastically reduces the internal raw data generation.
2.  **Aggregation Reduction:** Instead of streaming 4000 Bytes of raw floats every 5 seconds (as naive oversampling would require), the Edge Computing architecture extracts the statistical meaning and sends exactly **1 payload of 7 Bytes** (e.g., the string "1918.01") per window. 
**Result:** A **99.8% reduction** in network volume compared to a continuous-streaming approach.

*[INSERIRE SCREENSHOT EDGE SERVER LOGS E TTN LOGS QUI]*

### 5.3 End-to-End Latency and Jitter
The system's latency was profiled from the moment the Tumbling Window closes to the moment the Python Edge Server receives the MQTT packet:
* **TX Latency (ESP32 Processing):** Averages around **1.45 ms**.
* **Network Jitter:** The Python listener logs show a jitter ranging strictly between **+0.046s and +0.076s**. This proves that the FreeRTOS scheduling remains rock-solid, with network delays remaining under 80 milliseconds.

### 5.4 Radio Impact (WiFi vs LoRaWAN)
Physical measurements revealed the stark difference in radio profiles:
* **LoRa TX:** Peaks at **~174 mA** but requires an airtime of roughly 5.7 seconds for a robust SF10 transmission.
* **WiFi TX:** Spikes violently to **~255 mA (920 mW)** for just a few milliseconds. 

---

## 6. LLM Usage & Prompting Strategy

Throughout this assignment, Large Language Models (LLMs) were utilized as technical allies for brainstorming, architecture validation, and debugging.

* **Prompting Strategy:** Prompts were structured iteratively. Instead of asking "write the code for the assignment", prompts were domain-specific (e.g., *"How can I properly profile the absolute max sampling frequency of an ESP32 ADC without FreeRTOS tick interference?"* or *"Analyze these INA219 power readings during an MQTT TX phase, what is causing the 255mA spike?"*).
* **Code Quality & Opportunities:** The LLM provided excellent boilerplate code for the INA219 setup and FFT mathematical arrays. It was particularly useful in calculating the exact FreeRTOS tick offsets.
* **Limitations:** The LLM often struggled with real-world physical constraints. For instance, it initially suggested using Deep Sleep between 15 Hz samples, failing to account for the >100 ms hardware boot latency of the ESP32. This required critical human thinking and physical testing to correct the architecture by utilizing FreeRTOS Idle Tasks instead.

---

## 7. How to Run (Setup Instructions)

1.  **Clone the Repository:** `git clone <repo-url>`
2.  **Node A (Sender):** Open the `Node-A_Sender` folder in PlatformIO, build, and upload to the ESP32 WROOM.
3.  **Node B (Receiver):** Open the `Node-B_Receiver` folder. Rename `network_config_template.h` to `network_config.h` and insert your WiFi credentials and TTN LoRa keys. Upload to the Heltec V3.
4.  **Wiring:** Connect Node A's DAC pin (Pin 25) to Node B's ADC pin (Pin 7). Ensure both boards share a common GND.
5.  **Edge Server:** Run `python3 edge_server.py` on a machine connected to the same local network. Ensure Mosquitto is running on port 1883.
