# IoT Edge Computing & Adaptive Sampling System

## 1. Project Overview & Requirements Checklist
This project implements an end-to-end IoT system designed to collect, locally analyze (Edge Computing), and transmit sensor data to both a local Edge Server (via WiFi/MQTT) and a Cloud Server (via LoRaWAN/The Things Network). 

**Assignment Requirements:**

* Identify the maximum sampling frequency of the device
* Compute correctly the max freq of the input signal via FFT
* Compute correctly the optimal freq of the input signal (Adaptive Sampling)
* Compute correctly the aggregate function over a window (Tumbling Window)
* Evaluate correctly the saving in energy (Empirical validation via INA219)
* Evaluate correctly the communication cost & data volume
* Evaluate correctly the end-to-end latency & jitter
* Transmit the result to the edge server via MQTT + WiFi
* Transmit the result to the cloud server via LoRaWAN + TTN

---
<p align="center">
  <img src="./images/setup_hardware.jpeg" width="600" title="Hardware Setup">
</p>

## 2. System Architecture & Hardware Setup
To test the system in a real-world hardware environment, the architecture is not simulated via software. Instead, it relies on a physically separated hardware setup. While the central INA219 measurement circuit is mounted on a breadboard, the microcontrollers are placed off-board and connected via jumper wires, ensuring a strict isolation of power domains:

* **Signal Generator & Power Monitor (Node A - WROOM, kindly lent by Professor Vitaletti ;-) ):** Connected to the PC via USB. This board serves a dual purpose. First, it generates a real analog voltage signal via its DAC pin. Second, it acts as the logic analyzer, reading the INA219 sensor via I2C to stream real-time power metrics of the Heltec directly to the PC's Serial Monitor.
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
  <img src="./images/Pasted_Graphic_4.png" width="700" title="Raw Adaptive Sampling Plot (15.16 Hz)">
</p>

To render a readable visual comparison between the high-frequency and low-frequency states, a Zero-Order Hold (ZOH) algorithm can be applied to the telemetry for visualization purposes (creating a "stepped" graph). 

<p align="center">
  <img src="./images/Pasted_Graphic.png" width="700" title="ZOH vs Continuous Plot">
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
The aggregated value is published to a local Mosquitto broker under the topic `iot/assignment/nodeB/average`. The Heltec node maintains an active WiFi connection to ensure minimal E2E latency for local real-time monitoring. The receiving logic is handled by a custom Python script (`tools/edge_server.py`) which listens to the topic and calculates network jitter.

### 4.2 Cloud Server (LoRaWAN + TTN)
Simultaneously, the aggregated value is transmitted via the SX1262 LoRa chip to The Things Network (TTN) using OTAA (Over-The-Air Activation). To ensure real-world viability, the transmission was successfully tested outdoors (at the DIAG campus), reliably joining the network and transmitting with a Spreading Factor of 10 (SF10).

<p align="center">
  <img src="./images/setup_diag_lora.jpeg" width="600" title="Outdoor LoRaWAN Testing at DIAG">
</p>
*Figure X: Real-world LoRaWAN testing and debugging session at the university campus.*

A custom Javascript Payload Formatter is deployed on the TTN console to decode the hex payload (e.g., `31 38 39 33 2E 36 35`) back into the human-readable float value.

**TTN Custom Javascript Formatter:**
```javascript
function decodeUplink(input) {
  // Converts raw byte array to string
  var stringPayload = String.fromCharCode.apply(null, input.bytes);
  // Parses string to float
  var numericValue = parseFloat(stringPayload);
  return {
    data: { average_value: numericValue },
    warnings: [], errors: []
  };
}
```
---

### 5.1 Energy Savings (Empirical Validation via INA219)
The energy consumption was physically measured in real-time using an INA219 sensor routed directly through the battery terminals. The introduction of Adaptive Sampling yields massive, measurable energy savings, primarily by drastically reducing the CPU duty cycle.

The hardware footprints clearly show the algorithm in action:

1. **Oversampling State (The "Wall"):** During the initial 200 Hz exploration phase, the INA219 logs a continuous stream of **~131 mA (480 mW)**. The ESP32 is constantly engaged in high-speed ADC reads and CPU-intensive buffer management.
2. **Adaptive State (The "Breath"):** Once the FFT algorithm identifies the 5.08 Hz peak and adapts the system down to 15.16 Hz, the instantaneous power draw instantly plummets to **~58 mA (220 mW)**. The CPU now has significant "dead time" between samples.

<p align="center">
  <img src="./images/Volt_3.68_V.png" width="500" title="INA219 transitioning from Oversampling to Adaptive">
</p>
*Figure X: The exact moment the Adaptive Sampling triggers, halving the power consumption.*

**Addressing Sleeping Policy Latencies:**
At 15.16 Hz, the interval between samples is ~65 ms. The ESP32's physical boot latency to wake from Deep Sleep and restore memory is >100 ms. Therefore, a Deep Sleep policy is physically incompatible with this frequency. Instead, our implementation relies on FreeRTOS's `vTaskDelayUntil()`, placing the CPU in the lightweight *Idle Task* between samples, achieving a >50% reduction in power consumption without suffering any boot latencies.

**Radio TX Spikes (WiFi vs LoRaWAN):**
By closely analyzing the INA219 logs, we can spot the physical states of the modems, further validating the necessity of Edge Computing for battery-powered LPWAN IoT:

* **WiFi TX Spike:** While WiFi transmission consumes a massive instantaneous peak of **~255 mA (920 mW)**, it lasts only a few milliseconds. It appears as a single anomalous reading in the INA219 logs.

<p align="center">
  <img src="./images/Volt_3.73_V.jpg" width="600" title="INA219 capturing the instantaneous 255 mA WiFi TX Spike">
</p>

* **LoRaWAN TX Sustained Draw:** Conversely, a LoRaWAN TX peaks at roughly **~176 mA (630 mW)**. While the peak is lower than WiFi, the INA219 captures this value across *multiple consecutive readings*. As proven in section 5.4, a LoRa transmission at SF10 sustains this power draw for nearly **5.8 consecutive seconds**, causing a massively larger overall battery drain per payload compared to WiFi.

<p align="center">
  <img src="./images/Volt_3.72_V.jpg" width="600" title="INA219 capturing the sustained 176 mA LoRaWAN TX draw">
</p>

This physical evidence directly justifies the Tumbling Window aggregation: sending raw data continuously over LoRa would keep the modem locked in this 176 mA state, instantly killing the battery. Sending just 7 Bytes every 5 seconds limits this massive energy drain.

### 5.2 Data Volume & Network Overhead
By implementing Edge Computing (Tumbling Window) and Adaptive Sampling, the network bandwidth usage is slashed at two conceptually distinct levels:

1.  **Level 1 (Adaptive Sampling Reduction):** If the node streamed raw float data (4 Bytes) directly, 200 Hz would generate 800 Bytes/s. By adaptively dropping to 15.16 Hz, data generation falls to ~60 Bytes/s (a 92.5% reduction).
2.  **Level 2 (Tumbling Window Aggregation):** Instead of streaming raw floats at all, the Edge Computing architecture extracts the statistical meaning locally. Independent of the sampling rate, the network volume becomes constant: exactly **1 payload of 7 Bytes** (e.g., the string "1918.01") every 5 seconds.

**Result:** Compared to a naive continuous-streaming approach at 200 Hz (which would require sending 4000 Bytes per window), sending a 7-Byte aggregate yields a massive **99.8% reduction** in network volume.

<p align="center">
  <img src="./images/image_019e73.png" width="700" title="Python Edge Server Logs">
</p>
*Figure X: The Edge Server logs empirically validate the constant 7-Byte payload size and the E2E Jitter.*

### 5.3 End-to-End Latency and Jitter
The system's real-time reliability was profiled by analyzing logs from both the Edge Node and the Python Server.

* **TX Latency (ESP32 Processing):** The time required for the ESP32 to compute the mean, package the payload, and fire it to the WiFi router is incredibly low, averaging **1.45 ms**.
* **Network Jitter & Tick Math:** The Python listener logs show an End-to-End jitter strictly between **+0.046s and +0.076s**. This is not random network lag, but a mathematically expected outcome of FreeRTOS scheduling:
  * At 15.16 Hz, the ideal pause between samples is $1000 / 15.16 = 65.96$ ms.
  * FreeRTOS's `pdMS_TO_TICKS()` floors this to exactly **65 ms**.
  * Over a 5000 ms window, the OS performs $5000 / 65 = 76.9$ cycles, meaning the system consistently collects exactly **78 samples** per window. 
  * The CPU evaluates the "window closed" condition only upon waking from its 65 ms delay. This introduces a natural polling offset that perfectly aligns with the ~46-76 ms jitter measured on the receiving server, proving the temporal solidity of the OS.

<p align="center">
  <img src="./images/image_019eb1.png" width="600" title="ESP32 Serial Logs showing TX Latency">
</p>

### 5.4 Radio Impact (WiFi vs LoRaWAN)
Physical measurements and serial logs reveal the stark difference in the operational profiles of the two communication protocols, highlighting why Edge Computing is mandatory for LPWANs:

* **WiFi TX:** Highly efficient for local Edge communication. As shown in the latency tests, payload packaging and transmission take less than 2 milliseconds, though it produces violent current spikes (~255 mA / 920 mW).
* **LoRaWAN TX:** While offering massive physical range, LoRa introduces severe airtime constraints. Transmitting our optimized 7-Byte payload over SF10 requires roughly **5.8 seconds (5793 ms)** of airtime (while peaking at ~174 mA). 

This massive difference empirically proves the architecture's necessity: sending 4000 Bytes of raw data over LoRaWAN every 5 seconds would be physically impossible and violate TTN's Fair Use Policy. Sending 7 Bytes keeps the system compliant and fully functional.

<p align="center">
  <img src="./images/Reconnecting_to_devcu.png" width="500" title="LoRaWAN TX Airtime Log">
</p>
<p align="center">
  <img src="./images/Pasted_Graphic_14.png" width="700" title="TTN Console Data Uplink">
</p>

---
### 6 Preliminary Bonus Analysis & Limitations

The repository includes architectural implementations for **Bonus 1** (Dynamic Signal Testing) and **Bonus 2** (Anomaly Detection Filters). 

<p align="center">
  <img src="./images/bonus_benchmark_logs.png" width="600" title="Software logs proving the Adaptive logic works on different signals">
</p>

**Software Validation:**
As evidenced by the serial logs, the adaptive sampling logic is fully functional and reacts dynamically to signal complexity, scaling the sampling rate from **15.9 Hz** (92% saving) to **185 Hz** (7% saving) based on the detected frequency peaks.

**Incomplete Performance Evaluation:**
Due to project time constraints (and for my mental healthness ;-) ), the following evaluations were not finalized:
* **Bonus 1 Performance:** While the frequency switching works, a rigorous empirical measurement of the energy consumption for each specific signal type via INA219 was not completed.
* **Bonus 2 Accuracy:** The Hampel and Z-Score filter logic is integrated into the code (`Mode 3`), but the statistical performance analysis (True Positive Rate vs. False Positive Rate) for anomaly detection was not performed.

These sections serve as a **functional proof-of-concept**, demonstrating a scalable architecture capable of handling complex IoT tasks, though full empirical profiling remains for future iterations.

---

## 7. LLM Usage & Prompting Strategy

Throughout this assignment, **Gemini Pro** was utilized as an advanced technical sounding board and pair-programming assistant. 

**Tool Selection & Language:** All interactions with Gemini Pro were originally conducted in Italian (the prompt examples below have been translated into English for documentation purposes). While other AI coding assistants (such as Antigravity, frequently used for other workflows) were briefly tested, they struggled to effectively integrate with the PlatformIO ecosystem and the strict hardware constraints of the ESP32. Consequently, the core code architecture was entirely designed and structured by me, relying on the LLM strictly for modular logic validation, hardware interface boilerplate, and documentation synthesis rather than high-level architectural suggestions.

**Context-Driven Prompting:** To ensure the output aligned tightly with the assignment's specific constraints, prompts were highly contextualized. Instead of zero-shot requests, the LLM was continuously fed with my architectural decisions, the professor's notes on sampling theory, and raw empirical data. 
Examples of prompts used across the project lifecycle include:
* **(Phase 1 - Hardware & Signals):** *"How can we implement a precise 5 Hz sine wave generator on the ESP32 DAC using FreeRTOS? Standard delays are causing jitter; we need a strict tick-based method to ensure Node B receives a perfectly clean analog signal."*
* **(Phase 2 - Core Logic):** *"Given our initial 200 Hz oversampling phase, how can we correctly implement the ArduinoFFT library to analyze the buffer, find the maximum signal frequency, and calculate a safe, optimal adaptive sampling rate that respects the Nyquist theorem?"*
* **(Phase 3 - Profiling & Docs):** *"I have attached the INA219 power readings and my notes on the 3 physical phases of the ESP32 WiFi modem. Help me structure the Energy Savings section to scientifically prove the efficiency of the transition from 131mA to 58mA."*

**Code Quality & Synthesis:** The LLM proved exceptionally valuable in generating boilerplate for hardware interfaces (like the INA219), formatting the FFT mathematical arrays, and ultimately synthesizing scattered field notes into a cohesive, academically rigorous markdown report (I hope).

**Limitations & The Need for Human Oversight:** * **Extreme Context Dependency:** The primary limitation was the model's inherent "blindness" to the physical setup. If prompted generically, the LLM would default to standard, abstract IoT solutions that violated the strict timing constraints of this specific assignment. It required exhaustive context about the exact physical wiring and OS behavior to provide useful logic blocks.
* **Architectural Steering:** Because automated tools failed to grasp the PlatformIO and hardware interdependencies, it required a human engineer to firmly steer the development—enforcing the use of raw FreeRTOS tick math, rejecting incompatible software patterns, and validating that the generated code actually matched the physical behavior observed on the microcontrollers.

---

## 8. How to Run (Setup Instructions)

1.  **Clone the Repository:** `git clone <repo-url>`
2.  **Node A (Sender):** Open the `Node-A_Sender` folder in PlatformIO. Select the desired RUN_MODE in main.cpp. Build, and upload to the ESP32 WROOM.
3.  **Node B (Receiver):** Open the `Node-B_Receiver` folder. Navigate to the include/ directory, rename secrets_example.h to secrets.h and fill in your WiFi credentials, MQTT Broker IP, and TTN LoRa keys. In main.cpp, select the RUN_MODE and enable the desired transmission interface (WiFi or LoRa) by commenting/uncommenting the relative initialization functions. Build and upload the firmware to the Heltec V3
4.  **Wiring:** Connect Node A's DAC pin (Pin 25) to Node B's ADC pin (Pin 7). For power monitoring (INA219) : VCC -> WROOM 3.3V, SDA -> GPIO21 (WROOM), SCL -> GPIO22 (WROOM), VIN + -> Positive (+) terminal of the battery, VIN - -> 5V Heltec V3 (which act as the load). It is mandatory to connect all components (WROOM, Heltec, INA219, and Battery) to a Common GND rail on the breadboard to avoid floating voltages and signal noise.
5.  **Edge Server:** Run `python3 edge_server.py` on a machine connected to the same local network. Ensure Mosquitto is running on port 1883. *Note* : The Edge Server requires Eclipse Mosquitto installed and running. You also need the paho-mqtt Python library (pip install paho-mqtt) to handle the incoming data stream.
6.  **Cloud Server:** You have to be in range of a LoRaWAN Gateway (for example in the DIAG) and ensure the device is registered on The Things Network console.
