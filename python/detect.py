import json
import time
import os
from qu16_midi import Qu16MIDIController
from collections import deque
import numpy as np

# ========== Detection Parameters ==========
PEAK_HISTORY_LENGTH = 6
PERSISTENCE_THRESHOLD = 0.3
NARROWNESS_THRESHOLD = 1.2
RMS_THRESHOLD = 0.01
STALE_PEAK_THRESHOLD_SEC = 1.0  # Ignore peaks older than this

# ========== Helpers ==========
def write_json_safe(path, data, retries=5, delay=0.1):
    for _ in range(retries):
        try:
            with open(path, "w") as f:
                json.dump(data, f)
                return
        except PermissionError:
            time.sleep(delay)
    raise PermissionError(f"Could not write after {retries} attempts: {path}")

def read_json_safe(path, retries=5, delay=0.1):
    for _ in range(retries):
        try:
            with open(path, "r") as f:
                return f.read()
        except PermissionError:
            time.sleep(delay)
    raise PermissionError(f"Still locked after {retries} tries: {path}")

def feedback_confidence_score(fft_data, peak_bin):
    peak_history.append(peak_bin)
    same_count = sum(1 for b in peak_history if abs(b - peak_bin) <= 1)
    persistence_score = same_count / len(peak_history)

    peak_mag = fft_data[peak_bin]

    if 1 < peak_bin < len(fft_data) - 2:
        neighbors = (fft_data[peak_bin - 1] + fft_data[peak_bin + 1]) / 2
        if neighbors < 0.01:
            q_score = 5.0  # fallback for isolated spike
        else:
            q_score = peak_mag / (neighbors + 1e-6)
    else:
        q_score = 5.0  # edge bins fallback


    rms = np.sqrt(np.mean(np.square(fft_data)))
    print(f"Persistence: {persistence_score:.2f}, Q: {q_score:.1f}, RMS: {rms:.3f}, PeakMag: {peak_mag:.3f}")
    print(f"peak_mag > 0.02? {peak_mag > 0.02}")
    print(f"persistence > {PERSISTENCE_THRESHOLD}? {persistence_score > PERSISTENCE_THRESHOLD}")
    print(f"q_score > {NARROWNESS_THRESHOLD}? {q_score > NARROWNESS_THRESHOLD}")
    print(f"rms > {RMS_THRESHOLD}? {rms > RMS_THRESHOLD}")

    return (
        peak_mag > 0.02 and
        persistence_score > PERSISTENCE_THRESHOLD and
        q_score > NARROWNESS_THRESHOLD and
        rms > RMS_THRESHOLD
    )

def frequency_to_geq_band(freq):
    band_edges = [
        31.5, 40, 50, 63, 80, 100, 125, 160, 200, 250, 315, 400,
        500, 630, 800, 1000, 1250, 1600, 2000, 2500, 3150, 4000,
        5000, 6300, 8000, 10000, 12500, 16000
    ]
    closest = min(enumerate(band_edges), key=lambda x: abs(x[1] - freq))
    return closest[0]

# ========== Setup ==========
json_path = r"C:\Users\jamesdonkor\Windows\ShowSafe\Builds\VisualStudio2022\feedback.json"

qu = Qu16MIDIController()
peak_history = deque(maxlen=PEAK_HISTORY_LENGTH)
start_time = time.time()
print(f"Detector start time (epoch): {start_time:.2f}")

# ========== Main Loop ==========
try:
    while True:
        if os.path.exists(json_path):
            content = read_json_safe(json_path)
            print("JSON read:", content)

            try:
                data = json.loads(content)
                freq = data["frequency"]
                ch = data["channel"]
                timestamp = data.get("timestamp", 0.0)

                if freq <= 0.0:
                    print("Zero frequency")
                    time.sleep(0.5)
                    continue

                elapsed = time.time() - start_time
                age = elapsed - float(timestamp)
                if age > STALE_PEAK_THRESHOLD_SEC:
                    print(f"Skipping peak ({age:.2f} sec old)")
                    time.sleep(0.5)
                    continue

            except Exception as e:
                print(f"JSON read error: {e}")
                time.sleep(0.5)
                continue

            # ========== Simulate FFT Data ==========
            fft_size = 1024
            sample_rate = 44100
            bin_index = int(freq / sample_rate * fft_size)
            bin_index = max(1, min(bin_index, fft_size - 2))

            mock_fft = np.zeros(fft_size)
            mock_fft[bin_index] = 1.0
            if bin_index > 1:
                mock_fft[bin_index - 1] = 0.4
            if bin_index < fft_size - 1:
                mock_fft[bin_index + 1] = 0.4

            if feedback_confidence_score(mock_fft, bin_index):
                band = frequency_to_geq_band(freq)
                print(f"Feedback detected — cutting GEQ band {band}")
                print(f"Mapped {freq:.1f} Hz to GEQ band {band} (~{[31.5,40,50,63,80,100,125,160,200,250,315,400,500,630,800,1000,1250,1600,2000,2500,3150,4000,5000,6300,8000,10000,12500,16000][band]} Hz)")

                try:
                    qu.apply_eq_cut(band_num=band)
                except Exception as e:
                    print(f"MIDI Send Failed — {e}")
                    print("Attempting to reconnect MIDI...")
                    qu = Qu16MIDIController()
                    try:
                        qu.apply_eq_cut(band_num=band)
                    except Exception as retry_e:
                        print(f"Retry failed: {retry_e}")

                #Update JSON with confirmed band
                data["band"] = band
                write_json_safe(json_path, data)


            else:
                print(f"Peak at {freq:.1f} Hz ignored (not confirmed)")

        time.sleep(0.5)

except KeyboardInterrupt:
    qu.close()
    print("Exit")
