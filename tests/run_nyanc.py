import os
import subprocess

base_dir = os.path.dirname(os.path.abspath(__file__))
nyanc_dir = os.path.abspath(os.path.join(base_dir, '..'))
exe_path = os.path.join(nyanc_dir, 'NyanC.exe')

if not os.path.exists(exe_path):
    print(f"[ERROR] NyanC.exe not found at: {exe_path}")
    print("[HINT] Make sure you have built NyanC using 'mingw32-make' in the root directory.")
    exit(1)

folders = [f for f in os.listdir(base_dir) if os.path.isdir(os.path.join(base_dir, f)) and f.startswith("chapter_")]
folders.sort(key=lambda x: int(x.split('_')[1]))

success = 0
total = 0

for folder in folders:
    print(f"\n=== Running {folder} ===")
    folder_path = os.path.join(base_dir, folder)
    c_file = os.path.join(folder_path, f"{folder}.c")
    s_file = os.path.join(folder_path, f"{folder}.s")
    
    if os.path.isfile(c_file):
        total += 1
        cmd = [exe_path, "--emit", "--optimize", c_file]
        print(f"[*] Generating ASM for: {os.path.basename(c_file)}")
        
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode == 0 and os.path.exists(s_file):
            print(f"    [+] ASM Generation: SUCCESS -> {os.path.basename(s_file)} created!")
            success += 1
        else:
            print(f"    [-] ASM Generation: FAILED (Return Code: {result.returncode})")
            if result.stderr:
                print(f"        Error output:\n{result.stderr.strip()}")
            elif not os.path.exists(s_file):
                print(f"        [!] File {os.path.basename(s_file)} was not generated.")

print("-" * 50)
print(f"=== TEST SUMMARY: {success}/{total} ASM FILES GENERATED SUCCESSFULLY ===")