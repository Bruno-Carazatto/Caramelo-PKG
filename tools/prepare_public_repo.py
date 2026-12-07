#!/usr/bin/env python3
"""Prepare a sanitized local publication snapshot; never commit, create or push a repo."""
import argparse
import hashlib
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--dest', type=Path, default=ROOT / '.publicacao' / 'Caramelo-PKG')
args = parser.parse_args()
dest = args.dest.resolve()
if not dest.is_relative_to(ROOT / '.publicacao') or dest == ROOT / '.publicacao':
    parser.error('Destination must be a child of .publicacao inside this workspace')
if dest.exists():
    parser.error('Destination already exists; use a new snapshot directory')
dest.mkdir(parents=True)
folders = ('src','web','assets','certs','tests','tools','docs','licenses','third_party')
for folder in folders:
    shutil.copytree(ROOT / folder, dest / folder, ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
for name in ('README.md','LICENSE','Makefile','.gitignore','AGENTS.md','CHANGELOG.md','CONTRIBUTING.md'):
    shutil.copy2(ROOT / name, dest / name)

def sanitize(text):
    text = text.replace('/home/bruno/Área de trabalho/Projeto PS4','/workspace/Caramelo-PKG')
    text = text.replace('/home/bruno/Downloads','/arquivos-de-referencia')
    text = re.sub(r'/home/[^/\s"\\]+', '/home/usuario', text)
    text = re.sub(r'192\.168\.\d+\.(\d+)', lambda m: '192.0.2.' + m[1], text)
    return text
for path in (dest / 'docs').rglob('*'):
    if path.suffix in ('.md','.json','.txt'):
        text = path.read_text()
        path.write_text(sanitize(text))
agent = dest / 'AGENTS.md'
agent_text = agent.read_text().split('## Área local e cópia pública')[0]
agent.write_text(agent_text + '## Cópia pública\n\nEste checkout contém a linha de base e as evidências sanitizadas. Mantenha rascunhos e dados locais fora do histórico oficial até teste e aprovação do usuário. O preparador de snapshots não executa Git ou publicação.\n')

for source in (ROOT / 'src').rglob('*'):
    if source.is_file():
        target=dest / source.relative_to(ROOT)
        assert hashlib.sha256(source.read_bytes()).digest()==hashlib.sha256(target.read_bytes()).digest(), source
print(dest)
print('Runtime source unchanged; public documentation sanitized. No Git/network actions performed.')
