# Dopo la build "release" prepara in firmware/:
#   firmware.bin           aggiornamento dalla pagina /update
#   firmware-completo.bin  schede nuove, da scrivere all'indirizzo 0x0
# e si interrompe se dentro ci sono le credenziali di src/credentials.h
import os
import re
import shutil
import subprocess

Import("env")


def prepara(source, target, env):
    app = target[0].get_abspath()
    progetto = env.subst("$PROJECT_DIR")
    uscita = os.path.join(progetto, "firmware")
    os.makedirs(uscita, exist_ok=True)
    completo = os.path.join(env.subst("$BUILD_DIR"), "firmware-completo.bin")

    immagini = []
    for offset, percorso in env.get("FLASH_EXTRA_IMAGES", []):
        immagini += [env.subst(offset), env.subst(percorso)]
    immagini += [env.subst("$ESP32_APP_OFFSET"), app]
    subprocess.run([env.subst("$PYTHONEXE"), env.subst("$OBJCOPY"), "--chip", "esp32c3",
                    "merge_bin", "-o", completo] + immagini, check=True)

    credenziali = os.path.join(progetto, "src", "credentials.h")
    if os.path.exists(credenziali):
        with open(credenziali, encoding="utf-8") as f:
            valori = re.findall(r'WIFI_(?:SSID|PASSWORD)\s*=\s*"([^"]+)"', f.read())
        for percorso in (app, completo):
            with open(percorso, "rb") as f:
                dati = f.read()
            if any(v.encode() in dati for v in valori if not v.startswith(("TUO_", "TUA_"))):
                print("ERRORE: credenziali WiFi trovate in " + percorso)
                return 1

    shutil.copyfile(app, os.path.join(uscita, "firmware.bin"))
    shutil.copyfile(completo, os.path.join(uscita, "firmware-completo.bin"))
    print("Pronti in firmware/: nessuna credenziale WiFi trovata")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", prepara)
