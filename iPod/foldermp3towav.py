import os
from pydub import AudioSegment
from pydub.utils import mediainfo

def convert_audio_to_wav(input_folder, output_folder, bit_depth, sample_rate, input_format):
    if not os.path.exists(output_folder):
        os.makedirs(output_folder)
    
    for filename in os.listdir(input_folder):
        if filename.lower().endswith(f".{input_format}"):
            input_path = os.path.join(input_folder, filename)
            output_filename = os.path.splitext(filename)[0] + ".wav"
            output_path = os.path.join(output_folder, output_filename)
            
            try:
                audio = AudioSegment.from_file(input_path, format="ogg", codec="opus")

                audio = audio.set_frame_rate(sample_rate)
                
                if bit_depth == 8:
                    audio = audio.set_sample_width(1)
                elif bit_depth == 16:
                    audio = audio.set_sample_width(2)
                else:
                    print(f"Unsupported bit depth: {bit_depth}, using default 16-bit")
                    audio = audio.set_sample_width(2)
                
                audio.export(output_path, format="wav")
                print(f"Converted: {input_path} -> {output_path}")
            except Exception as e:
                print(f"Error processing {input_path}: {e}")


input_format = "opus"  # Change to "mp3" for MP3 files
# Example usage
input_folder = "C:\\Users\\krish\\Downloads\\Gaga"
output_folder = "C:\\Users\\krish\\Downloads\\MSPM0_ValvanoWare\\Song bins"
convert_audio_to_wav(input_folder, output_folder, 16, 44100, input_format)