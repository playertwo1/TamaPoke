#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Escolhe qual dos 3 modos a placa liga no proximo boot, escrevendo a otadata por USB.

  python tools/boot_mode.py status                 # mostra o modo ativo (so le)
  python tools/boot_mode.py pokemon                # trabalho | programacao | pokemon
  python tools/boot_mode.py programacao --port COM7

Usa esptool (python -m esptool). Nao depende de nenhum dos apps. A tabela esperada e tools/partitions_3modos.csv.
"""
import argparse
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

OTADATA_OFF = 0xE000
SECTOR = 0x1000
N_OTA = 3
MODOS = {'trabalho': 0, 'programacao': 1, 'pokemon': 2}  # ota_0, ota_1, ota_2
NOMES = {v: k for k, v in MODOS.items()}


def crc_entrada(seq):
    """crc32_le(UINT32_MAX, &seq, 4) da ROM do ESP32: zlib com valor inicial 0xFFFFFFFF."""
    return zlib.crc32(struct.pack('<I', seq), 0xFFFFFFFF)


def ler_entradas(otadata):
    """Devolve [(seq, valida)] dos 2 setores da otadata (seq 0 = vazio)."""
    saida = []
    for s in range(2):
        e = otadata[s * SECTOR:s * SECTOR + 32]
        seq, = struct.unpack('<I', e[:4])
        crc, = struct.unpack('<I', e[28:32])
        ok = seq != 0xFFFFFFFF and crc == crc_entrada(seq)
        saida.append((seq if ok else 0, ok))
    return saida


def slot_ativo(otadata, n_ota=N_OTA):
    """Slot que o bootloader escolhe: maior seq valida, (seq - 1) % n_ota. None sem otadata valida (liga ota_0)."""
    seqs = [seq for seq, ok in ler_entradas(otadata) if ok]
    return (max(seqs) - 1) % n_ota if seqs else None


def nova_otadata(otadata, slot, n_ota=N_OTA):
    """Otadata de 2 setores que faz o bootloader escolher `slot`: grava, no setor da seq menor, a menor
    seq acima da maior atual com (seq - 1) % n_ota == slot. O outro setor fica como estava."""
    entradas = ler_entradas(otadata)
    maior = max(seq for seq, _ in entradas)
    seq = maior + 1
    while (seq - 1) % n_ota != slot:
        seq += 1
    alvo = 0 if entradas[0][0] <= entradas[1][0] else 1
    novo = bytearray(otadata)
    entrada = struct.pack('<I', seq) + b'\xff' * 20 + struct.pack('<I', 0xFFFFFFFF) + struct.pack('<I', crc_entrada(seq))
    novo[alvo * SECTOR:(alvo + 1) * SECTOR] = entrada + b'\xff' * (SECTOR - len(entrada))
    return bytes(novo), alvo


def esptool(args, porta):
    cmd = [sys.executable, '-m', 'esptool', '--port', porta, '--baud', '921600'] + args
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit(f'esptool falhou:\n{r.stdout}\n{r.stderr}')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('modo', choices=['status'] + list(MODOS))
    ap.add_argument('--port', default='COM7')
    a = ap.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        arq = Path(tmp) / 'otadata.bin'
        esptool(['read-flash', hex(OTADATA_OFF), hex(2 * SECTOR), str(arq)], a.port)
        atual = arq.read_bytes()
        slot = slot_ativo(atual)
        print('modo ativo:', NOMES.get(slot, 'ninguem (liga ota_0)') if slot is not None else 'ninguem (liga ota_0)')
        if a.modo == 'status':
            return
        if slot == MODOS[a.modo]:
            print('ja esta nesse modo; nada a gravar')
            return
        novo, setor = nova_otadata(atual, MODOS[a.modo])
        assert slot_ativo(novo) == MODOS[a.modo]
        arq.write_bytes(novo[setor * SECTOR:(setor + 1) * SECTOR])
        esptool(['write-flash', hex(OTADATA_OFF + setor * SECTOR), str(arq)], a.port)
        print('gravado: a placa liga em', a.modo, 'no proximo boot (esptool ja reiniciou a placa)')


if __name__ == '__main__':
    main()
