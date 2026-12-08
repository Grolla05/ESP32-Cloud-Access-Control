#!/usr/bin/env python3
"""Gera SENHA_SAL e SENHA_HASH para o secrets.h (a sequência nunca fica no firmware).

Uso:  python tools/gerar_hash.py            (pergunta a sequência sem ecoar)
      python tools/gerar_hash.py --sal meu-sal

hash = SHA-256( sal + ":" + sequência ), sequência de 3 a 4 dígitos entre 1 e 4.
"""
import argparse
import getpass
import hashlib
import secrets
import sys


def gerar_hash(sal: str, sequencia: str) -> str:
    return hashlib.sha256(f"{sal}:{sequencia}".encode()).hexdigest()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--sal", help="sal a usar (padrão: aleatório)")
    args = ap.parse_args()

    seq = getpass.getpass("Sequência dos botões (ex.: 1324): ").strip()
    if not (3 <= len(seq) <= 4) or any(c not in "1234" for c in seq):
        print("A sequência precisa ter 3 ou 4 dígitos entre 1 e 4.", file=sys.stderr)
        return 1
    sal = args.sal or secrets.token_hex(8)
    print("\nCole no sketch_cloud_access_control/secrets.h:\n")
    print(f'#define SENHA_SAL  "{sal}"')
    print(f'#define SENHA_HASH "{gerar_hash(sal, seq)}"')
    return 0


if __name__ == "__main__":
    sys.exit(main())
