import os
import wave
import struct

class AudioCleaner:
    def __init__(self, threshold=400):
        # Threshold for silence. In 16-bit audio (0 to 32767), 400 is a safe low-level noise floor.
        self.threshold = threshold

    def process_audio(self, input_path, output_path):
        try:
            with wave.open(input_path, 'rb') as wav_in:
                # Extract audio parameters
                channels = wav_in.getnchannels()
                sample_width = wav_in.getsampwidth()
                framerate = wav_in.getframerate()
                n_frames = wav_in.getnframes()
                
                # We only process standard 16-bit mono/stereo files for simplicity
                if sample_width != 2:
                    print(f"Skipping {os.path.basename(input_path)}: Not a 16-bit WAV file.")
                    return False

                raw_data = wav_in.readframes(n_frames)
                
                # Unpack the raw bytes into integers
                total_samples = n_frames * channels
                unpack_format = f"<{total_samples}h" 
                samples = struct.unpack(unpack_format, raw_data)

                # Find the start index (first sound above threshold)
                start_idx = 0
                for i, sample in enumerate(samples):
                    if abs(sample) > self.threshold:
                        start_idx = i
                        break

                # Find the end index (last sound above threshold)
                end_idx = len(samples) - 1
                for i in range(len(samples) - 1, -1, -1):
                    if abs(samples[i]) > self.threshold:
                        end_idx = i
                        break

                # If the file was literally pure silence, skip it
                if start_idx >= end_idx:
                    print(f"Skipping {os.path.basename(input_path)}: No heartbeat detected.")
                    return False

                # Slice the active audio
                active_samples = samples[start_idx:end_idx + 1]
                active_bytes = struct.pack(f"<{len(active_samples)}h", *active_samples)

            # Write the cleaned data to the new folder
            with wave.open(output_path, 'wb') as wav_out:
                wav_out.setnchannels(channels)
                wav_out.setsampwidth(sample_width)
                wav_out.setframerate(framerate)
                wav_out.writeframes(active_bytes)
                
            return True

        except Exception as e:
            print(f"Error processing {os.path.basename(input_path)}: {e}")
            return False

    def clean_directory(self, input_dir, output_dir):
        if not os.path.exists(input_dir):
            print(f"Folder '{input_dir}' not found. Skipping.")
            return

        os.makedirs(output_dir, exist_ok=True)
        print(f"--- Processing {input_dir} ---")
        
        count = 0
        for filename in os.listdir(input_dir):
            if filename.lower().endswith(".wav"):
                in_path = os.path.join(input_dir, filename)
                out_path = os.path.join(output_dir, filename)
                
                if self.process_audio(in_path, out_path):
                    count += 1
                    
        print(f"Successfully cleaned {count} files and saved to '{output_dir}'.\n")

if __name__ == "__main__":
    # Instantiate the OOP class
    cleaner = AudioCleaner(threshold=400)
    
    # Run the cleaner on both datasets
    cleaner.clean_directory("raw_normal", "clean_normal")
    cleaner.clean_directory("raw_murmur", "clean_murmur")
    
    print("Data pipeline execution complete. Ready for Edge Impulse upload.")