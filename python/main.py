# main.py
import subprocess
import time
import threading
import os
import sys

def run_detect():
    print("Starting Feedback Detection...")
    os.system(f"{sys.executable} detect.py")

def launch_juce():
    juce_exe = r"C:\Users\jamesdonkor\Windows\ShowSafe\Builds\VisualStudio2022\x64\Debug\Standalone Plugin\ShowSafe.exe"
    if os.path.exists(juce_exe):
        print("Launching JUCE")
        subprocess.Popen([juce_exe])
    else:
        print("ShowSafe.exe not found")

def main():
    print("ShowSafe Launcher")
    juce_thread = threading.Thread(target=launch_juce)
    detect_thread = threading.Thread(target=run_detect)

    juce_thread.start()
    time.sleep(2)   
    detect_thread.start()
 
    detect_thread.join()

if __name__ == "__main__":
    main()
 