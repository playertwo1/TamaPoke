#!/usr/bin/env python3
"""Tests de las herramientas del taller (tools/) y de los ficheros generados.

  python3 test/test_tools.py
"""
import hashlib
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.path.join(ROOT, 'tools')
sys.path.insert(0, TOOLS)


def nombres_gyms():
    """Los nombres de gyms.h por idioma: {'EN': {'leader', 'city', 'badge', 'league'}, 'ZH': ...},
    cada uno el literal tal cual (con comillas), o None si en ese idioma sale el ingles."""
    import test_i18n_formats as fmt
    with open(os.path.join(ROOT, 'gyms.h'), encoding='utf-8') as fh:
        gh = fh.read()
    cad = r'"(?:[^"\\]|\\.)*"'
    personas = re.findall(r'\{ (' + cad + r'), (?:TY_\w+|0xFF),', gh)  # los 72 lideres y los 45 de la liga
    ciudades = re.findall(r'\}, (' + cad + '), (' + cad + r') \},', gh)
    assert len(personas) == 72 + 45 and len(ciudades) == 72, 'gyms.h sin 72 gimnasios y 45 de liga'
    en = {'leader': personas[:72], 'city': [c for c, _ in ciudades], 'badge': [b for _, b in ciudades],
          'league': personas[72:]}
    out = {'EN': en}
    for lang in fmt.LANGS[1:]:
        m = re.search(r'\bGYM_NAMES_' + lang + r'\b[^{]*\{(.*?)\n\};', gh, re.S)
        if not m:  # sin tabla: todo en ingles
            out[lang] = {k: [None] * len(v) for k, v in en.items()}
            continue
        todos = [None if t == 'nullptr' else t for t in fmt.ENTRY_RE.findall(m.group(1)) if not t.startswith('//')]
        assert len(todos) == 3 * 72 + 45, f'GYM_NAMES_{lang} tiene {len(todos)} nombres'
        out[lang] = {'leader': todos[:72], 'city': todos[72:144], 'badge': todos[144:216], 'league': todos[216:]}
    return out


@unittest.skipUnless(shutil.which('ffmpeg'), 'sin ffmpeg')
class TestVoice(unittest.TestCase):
    """tools/voice.py deja las grabaciones en el unico formato que la placa toca (voice.h)."""

    def test_convierte_a_wav_16k_mono_16_bits(self):
        import struct
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, 'grab.m4a')  # como las del movil: 44,1 kHz estereo, con silencio delante
            subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', 'anullsrc=r=44100:cl=stereo:d=1',
                            '-f', 'lavfi', '-i', 'sine=frequency=440:duration=1:sample_rate=44100',
                            '-filter_complex', '[1]aformat=channel_layouts=stereo[s];[0][s]concat=n=2:v=0:a=1',
                            src], check=True)
            out = os.path.join(tmp, 'voces')
            r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), out, '--desde', '13', src],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)
            with open(os.path.join(out, '13.wav'), 'rb') as fh:
                h = fh.read()
            self.assertEqual(h[:4], b'RIFF')
            fmt, ch, rate = struct.unpack('<HHI', h[20:28])
            bits = struct.unpack('<H', h[34:36])[0]
            self.assertEqual((fmt, ch, rate, bits), (1, 1, 16000, 16))
            self.assertEqual(h[36:40], b'data')  # cabecera minima: sin LIST
            segundos = (len(h) - 44) / 32000
            self.assertLess(segundos, 1.4)  # el segundo de silencio de delante se quita
            self.assertGreater(segundos, 0.7)

    def test_una_grabacion_en_silencio_es_un_error(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, 'mudo.m4a')
            subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', 'anullsrc=r=44100:cl=mono:d=2', src],
                           check=True)
            out = os.path.join(tmp, 'voces')
            r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), out, src],
                               capture_output=True, text=True)
            self.assertNotEqual(r.returncode, 0)
            self.assertFalse(os.path.exists(os.path.join(out, '00.wav')))  # ni rota ni vacia
            self.assertEqual([f for f in os.listdir(out) if f.endswith('.wav')], [])

    def test_no_pasa_de_14(self):
        r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), '/tmp/x', '--desde', '13', 'a', 'b'],
                           capture_output=True, text=True)
        self.assertNotEqual(r.returncode, 0)


@unittest.skipUnless(importlib.util.find_spec('serial'), 'sin pyserial')  # send_sd.py lo importa al empezar
class TestSendSd(unittest.TestCase):
    def test_dir_sin_ficheros_no_sube_los_sprites(self):
        # sin *.wav, "--dir voice/<amigo>" subia todos los sprites a esa carpeta: ahora para antes de abrir el puerto
        r = subprocess.run([sys.executable, os.path.join(TOOLS, 'send_sd.py'), '--port', '/dev/no-existe',
                            '--dir', 'voice/1a2b3c4d'], capture_output=True, text=True, timeout=30)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn('voice/1a2b3c4d', r.stderr)
        self.assertNotIn('puerto', r.stdout)


class TestPrivacyCheck(unittest.TestCase):
    """Es la red de seguridad antes de publicar: un argumento mal puesto no puede acabar en un "limpio"
    sobre otra cosa (antes, --tree sin REV escaneaba en silencio los archivos locales)."""

    def correr(self, *args):
        return subprocess.run([sys.executable, os.path.join(TOOLS, 'privacy_check.py'), *args],
                              capture_output=True, text=True, cwd=ROOT, stdin=subprocess.DEVNULL, timeout=60)

    def test_tree_y_commits_sin_rev_fallan(self):
        for opt in ('--tree', '--commits'):
            with self.subTest(opt=opt):
                r = self.correr(opt)
                self.assertNotEqual(r.returncode, 0, r.stdout)
                self.assertNotIn('limpio', r.stdout)

    def test_argumentos_de_mas_o_desconocidos_fallan(self):
        for args in (('--tree', 'HEAD', 'otro'), ('--commits', 'HEAD', 'otro'), ('--arbol', 'HEAD'),
                     ('HEAD',), ('--hook', 'a', 'b', 'c')):
            with self.subTest(args=args):
                r = self.correr(*args)
                self.assertNotEqual(r.returncode, 0, r.stdout)
                self.assertNotIn('limpio', r.stdout)


class TestToolsCompile(unittest.TestCase):
    def test_todos_los_scripts_compilan(self):
        scripts = sorted(f for f in os.listdir(TOOLS) if f.endswith('.py'))
        self.assertTrue(scripts, 'no se encontro ningun script en tools/')
        for name in scripts:
            with self.subTest(script=name):
                with open(os.path.join(TOOLS, name), encoding='utf-8') as fh:
                    src = fh.read()
                try:
                    compile(src, name, 'exec')
                except SyntaxError as e:
                    self.fail(f'{name} no compila: {e}')

    def test_los_scripts_ejecutables_declaran_shebang(self):
        if os.name == 'nt':
            # Windows does not expose the Git executable bit through os.access.
            entries = subprocess.check_output(
                ['git', 'ls-files', '--stage', '-z', '--', 'tools/*.py'], cwd=ROOT)
            paths = [os.path.join(ROOT, entry.split(b'\t', 1)[1].decode('utf-8'))
                     for entry in entries.split(b'\0') if entry.startswith(b'100755 ')]
        else:
            paths = [os.path.join(TOOLS, name) for name in sorted(os.listdir(TOOLS))
                     if name.endswith('.py')]
            paths = [path for path in paths if os.access(path, os.X_OK)]
        for path in paths:
            with open(path, 'rb') as fh:
                self.assertTrue(fh.readline().startswith(b'#!'),
                                f'{os.path.basename(path)} es ejecutable pero no tiene shebang')


class TestDexData(unittest.TestCase):
    """Invariantes de la fuente de datos de la Pokedex."""

    @classmethod
    def setUpClass(cls):
        from dex_data import DEX, TYPE_ACCENTS, CLASSIC, RARE, LEGENDARY, SLUGS
        from dex_stats import BASE_STATS
        cls.DEX, cls.ACCENTS, cls.CLASSIC = DEX, TYPE_ACCENTS, CLASSIC
        cls.RARE, cls.LEGENDARY, cls.SLUGS = RARE, LEGENDARY, SLUGS
        cls.STATS = BASE_STATS
        cls.byNum = {row[0]: row for row in DEX}

    def test_estan_las_1025_especies_sin_huecos_ni_repetidos(self):
        nums = [row[0] for row in self.DEX]
        self.assertEqual(len(nums), 1025)
        self.assertEqual(sorted(nums), list(range(1, 1026)))

    def test_los_slugs_son_unicos_y_en_minusculas(self):
        slugs = [row[1] for row in self.DEX]
        self.assertEqual(len(set(slugs)), len(slugs), 'hay slugs repetidos')
        for s in slugs:
            self.assertEqual(s, s.lower(), f'slug con mayusculas: {s}')
            self.assertTrue(s.isascii(), f'slug no ASCII: {s}')

    def test_los_nombres_de_pantalla_son_ascii_en_mayusculas(self):
        # la fuente GFX del firmware no tiene acentos ni minusculas
        for num, slug, display, *_ in self.DEX:
            self.assertTrue(display.isascii(), f'{num} {display} no es ASCII')
            self.assertEqual(display, display.upper(), f'{num} {display} lleva minusculas')
            self.assertLessEqual(len(display), 12, f'{num} {display} no cabe en pantalla')

    def test_las_evoluciones_apuntan_a_especies_reales(self):
        for num, slug, display, tipo, evo, lvl in self.DEX:
            if evo:
                self.assertIn(evo, self.byNum, f'{display} evoluciona a {evo}, que no existe')
                self.assertNotEqual(evo, num, f'{display} evoluciona a si mismo')
                self.assertGreater(lvl, 0, f'{display} evoluciona sin nivel')
            else:
                self.assertEqual(lvl, 0, f'{display} es forma final pero tiene nivel {lvl}')

    def test_ninguna_cadena_evolutiva_hace_bucle(self):
        for num in self.byNum:
            seen, cur = set(), num
            while cur and self.byNum[cur][4]:
                self.assertNotIn(cur, seen, f'bucle evolutivo desde {num}')
                seen.add(cur)
                cur = self.byNum[cur][4]
                self.assertLessEqual(len(seen), 5, f'cadena demasiado larga desde {num}')

    def test_todos_los_tipos_tienen_color(self):
        for num, slug, display, tipo, *_ in self.DEX:
            self.assertIn(tipo, self.ACCENTS, f'{display}: tipo "{tipo}" sin color')

    def test_los_colores_son_hex_de_6_digitos(self):
        for tipo, col in self.ACCENTS.items():
            self.assertRegex(col, r'^#[0-9a-fA-F]{6}$', f'color raro en {tipo}: {col}')

    def test_las_rarezas_apuntan_a_formas_base(self):
        evolucionadas = {row[4] for row in self.DEX if row[4]}
        for num in sorted(self.RARE | self.LEGENDARY):
            self.assertIn(num, self.byNum, f'rareza para una especie inexistente: {num}')
            self.assertNotIn(num, evolucionadas,
                             f'{self.byNum[num][2]} solo sale por evolucion: la rareza no le sirve')
        self.assertFalse(self.RARE & self.LEGENDARY, 'una especie no puede ser rara y legendaria')

    def test_los_iniciales_clasicos_existen(self):
        from dex_data import BRANCHES
        evolucionadas = {row[4] for row in self.DEX if row[4]} | {t for v in BRANCHES.values() for t in v}
        for num in self.CLASSIC:
            self.assertIn(num, self.byNum, f'inicial inexistente: {num}')
            self.assertNotIn(num, evolucionadas, f'{self.byNum[num][2]} no puede ser inicial')

    def test_hay_stats_base_de_todas(self):
        for num in self.byNum:
            self.assertIn(num, self.STATS, f'faltan stats de {self.byNum[num][2]}')
            hp, atk, dfn, spe = self.STATS[num]
            for v in (hp, atk, dfn, spe):
                self.assertTrue(0 < v <= 255, f'stat fuera de rango en {self.byNum[num][2]}: {v}')

class TestGeneratedFiles(unittest.TestCase):
    """dex.h esta generado: si no coincide con su generador, alguien lo edito a mano."""

    def test_gen_dex_reproduce_dex_h(self):
        tmp = tempfile.mkdtemp(prefix='tamapoke-gen-')
        try:
            shutil.copytree(TOOLS, os.path.join(tmp, 'tools'))
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_dex.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_dex.py fallo:\n{r.stderr}')
            generated = os.path.join(tmp, 'dex.h')
            self.assertTrue(os.path.exists(generated), 'gen_dex.py no escribio dex.h')
            with open(generated) as a, open(os.path.join(ROOT, 'dex.h')) as b:
                self.assertEqual(a.read(), b.read(),
                                 'dex.h no coincide con lo que genera tools/gen_dex.py '
                                 '(vuelve a generarlo en vez de editarlo a mano)')
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def test_gen_mega_list_reproduce_megas_ts(self):
        archivo = 'website/lib/megas.ts'
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            shutil.copytree(TOOLS, os.path.join(tmp, 'tools'))
            mega_h = shutil.copy(os.path.join(ROOT, 'mega.h'), tmp)
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_mega_list.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_mega_list.py fallo:\n{r.stderr}')
            with open(os.path.join(tmp, archivo), 'rb') as a, open(os.path.join(ROOT, archivo), 'rb') as b:
                generado = a.read()
                self.assertEqual(generado, b.read(), f'{archivo} no coincide con tools/gen_mega_list.py '
                                 '(vuelve a generarlo en vez de editarlo a mano)')
            with open(mega_h, encoding='utf-8') as fh:
                tabla = re.search(r'\bMEGA_FORMS\[\]\s*=\s*\{(.*?)\};', fh.read(), re.S)
            self.assertIsNotNone(tabla, 'no se encontro MEGA_FORMS en mega.h')
            formas = sum(linea.lstrip().startswith('{') for linea in tabla.group(1).splitlines())
            entradas = sum(linea.lstrip().startswith(b'{ dex:') for linea in generado.splitlines())
            self.assertEqual(entradas, formas, f'{archivo} debe incluir una entrada por forma de MEGA_FORMS')

    def test_gen_gyms_reproduce_gyms_h(self):
        # gen_gyms.py escribe gyms.h y, desde la 7.12a, los equipos rivales (gyms_plans.h, tools/gyms_plans.json y
        # docs/battle/lideres-planos.md; 7.13: y docs/battle/elite-campeoes.md): en un arbol temporal con los .h de la lucha que lee, y comparado con lo del repo
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            os.makedirs(os.path.join(tmp, 'tools'))
            os.makedirs(os.path.join(tmp, 'docs', 'battle'))
            for f in ('gen_gyms.py', 'gym_plans.py', 'gyms_data.json'):
                shutil.copy(os.path.join(TOOLS, f), os.path.join(tmp, 'tools'))
            for f in ('battle_data.h', 'battle_moves.h', 'dex.h'):  # dex.h: nombres de especie del plan de la liga (7.13)
                shutil.copy(os.path.join(ROOT, f), tmp)
            salidas = ('gyms.h', 'gyms_plans.h', os.path.join('tools', 'gyms_plans.json'),
                       os.path.join('docs', 'battle', 'lideres-planos.md'),
                       os.path.join('docs', 'battle', 'elite-campeoes.md'))
            huellas = []
            for seed in ('1', '2'):  # dos corridas en el mismo directorio con distinto orden de hash
                r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_gyms.py')],
                                   capture_output=True, text=True, env={**os.environ, 'PYTHONHASHSEED': seed})
                self.assertEqual(r.returncode, 0, f'gen_gyms.py fallo:\n{r.stderr}')
                huellas.append({})
                for name in salidas:
                    with open(os.path.join(tmp, name), 'rb') as fh:
                        huellas[-1][name] = hashlib.md5(fh.read()).hexdigest()
            self.assertEqual(huellas[0], huellas[1], 'gen_gyms.py dos veces no da los mismos ficheros')
            for name in salidas:
                with open(os.path.join(tmp, name), 'rb') as a, open(os.path.join(ROOT, name), 'rb') as b:
                    self.assertEqual(a.read(), b.read(), f'{name} no coincide con lo que genera tools/gen_gyms.py '
                                     '(vuelve a generarlo en vez de editarlo a mano)')

    def test_los_ficheros_generados_avisan_de_que_lo_son(self):
        for name in ('dex.h', 'species.h', 'website/lib/megas.ts', 'battle_data.h'):
            with open(os.path.join(ROOT, name), encoding='utf-8') as fh:
                head = fh.read(400)
            self.assertIn('GENERADO', head, f'{name} deberia decir que esta generado')


class TestBattleData(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with open(os.path.join(ROOT, 'battle_data.h'), encoding='ascii') as fh:
            cls.header = fh.read()
        rows = re.findall(r'^  \{ \{ ([0-9, ]+) \}, (\d+), (\d+) \},  // (\d+)$',
                          cls.table('BATTLE_TBL'), re.M)
        cls.indices = [int(dex) for _, _, _, dex in rows]
        cls.species = {int(dex): int(lo) | (int(hi) << 8) for _, lo, hi, dex in rows}

    @classmethod
    def table(cls, name):
        return re.search(r'\b' + name + r'\[.*?\] = \{(.*?)\n\};',
                         cls.header, re.S).group(1)

    def test_estan_todas_las_especies_en_orden(self):
        self.assertEqual(self.indices, list(range(1026)))

    def test_tipos_de_charizard_y_pikachu(self):
        self.assertEqual(self.species[6] & 31, 1)
        self.assertEqual((self.species[6] >> 5) & 31, 9)
        self.assertEqual((self.species[25] >> 5) & 31, 31)

    def test_soporte_de_clefairy_clefable_y_bronzong(self):
        for dex, effect in ((35, 4), (36, 4), (437, 7)):
            with self.subTest(dex=dex):
                self.assertEqual((self.species[dex] >> 10) & 15, effect)

    def test_pasivas_incluyen_habilidades_ocultas(self):
        for dex, effect in ((130, 9), (74, 10), (127, 11)):
            with self.subTest(dex=dex):
                self.assertEqual((self.species[dex] >> 14) + 9, effect)

    def test_eficacia_de_atacante_contra_defensor(self):
        chart = [list(map(int, re.findall(r'\d+', row)))
                 for row in re.findall(r'\{([^}]+)\}', self.table('TYPE_CHART'))]
        self.assertEqual([len(row) for row in chart], [18] * 18)
        for attack, defense, factor in ((1, 3, 3), (2, 1, 3), (0, 13, 0), (4, 8, 0),
                                        (1, 2, 1), (14, 17, 0), (13, 0, 0)):
            with self.subTest(ataque=attack, defensa=defense):
                self.assertEqual(chart[attack][defense], factor)

    def test_soporte_predeterminado_de_todos_los_tipos(self):
        self.assertEqual(list(map(int, re.findall(r'\d+', self.table('TYPE_DEFAULT_SUPPORT')))),
                         [2, 0, 2, 2, 6, 3, 0, 9, 5, 6, 7, 3, 5, 9, 0, 9, 5, 2])

    def test_rechaza_stat_mayor_de_un_byte(self):
        from gen_battle import base_stat, species_values

        rows = [{'pokemon_id': '6', 'stat_id': '1', 'base_stat': '256'}]
        with self.assertRaisesRegex(ValueError, r'pokemon_stats\.csv: especie 6.*256'):
            species_values(rows, 'stat_id', base_stat)

    def test_rechaza_identificador_de_tipo_desconocido(self):
        from gen_battle import type_ids

        with self.assertRaisesRegex(ValueError, r'types\.csv: tipo desconocido invented'):
            type_ids([{'id': '20', 'identifier': 'invented'}])

    def test_rechaza_especie_sin_stats_o_tipo_primario(self):
        from gen_battle import pack_species

        with self.assertRaisesRegex(ValueError, r'pokemon_stats\.csv:.*especie 6'):
            pack_species(6, {}, {1: 1})
        with self.assertRaisesRegex(ValueError, r'pokemon_types\.csv:.*especie 6'):
            pack_species(6, dict.fromkeys(range(1, 7), 100), {})

    def test_rechaza_csv_sin_columna_y_fallo_de_descarga(self):
        from pathlib import Path
        from unittest.mock import patch

        import gen_battle

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            cache = root / 'cache'
            cache.mkdir()
            header = root / 'battle_data.h'
            header.write_bytes(b'previo')
            with patch.multiple(gen_battle, ROOT=root, CSV_DIR=cache):
                with patch.object(subprocess, 'run', side_effect=subprocess.CalledProcessError(22, 'curl')):
                    with self.assertRaisesRegex(ValueError, r'types\.csv:.*curl'):
                        gen_battle.main()
                (cache / 'types.csv').write_text('id\n1\n', encoding='ascii')
                with self.assertRaisesRegex(ValueError, r'types\.csv: faltan columnas: identifier'):
                    gen_battle.main()
            self.assertEqual(header.read_bytes(), b'previo')


class TestSketchSanity(unittest.TestCase):
    """Comprobaciones baratas sobre el .ino que no necesitan compilarlo."""

    @classmethod
    def setUpClass(cls):
        # el sketch esta repartido en pestañas: TamaPoke.ino y las demas .ino
        cls.ino = {}
        for nombre in sorted(f for f in os.listdir(ROOT) if f.endswith('.ino')):
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                cls.ino[nombre] = fh.read()
        assert 'TamaPoke.ino' in cls.ino

    def test_ningun_numero_de_pokedex_cabe_en_8_bits(self):
        # Desde gen 2-3 hay especies por encima de 255: un uint8_t las trunca
        # en silencio (la 257 cargaba el sprite de la 1). Ni parametros ni
        # variables de 8 bits con nombre de especie en el firmware.
        # (los arrays como dexReg[] son bitmaps de bytes: esos si)
        patron = re.compile(r'\buint8_t[\s*&]+(dex\w*|species\w*|eggTarget|evolvesTo|galleryDetail)\b(?!\s*\[)')
        fuentes = [f for f in os.listdir(ROOT) if f.endswith(('.ino', '.cpp', '.h'))]
        for nombre in fuentes:
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                for lineno, line in enumerate(fh, 1):
                    code = line.split('//')[0]
                    with self.subTest(fichero=nombre, linea=lineno):
                        self.assertIsNone(patron.search(code), f'{nombre}:{lineno}: {code.strip()}')

    def test_el_sketch_no_lleva_caracteres_no_ascii_en_literales_de_pantalla(self):
        # los comentarios pueden llevar lo que quieran; los literales, no:
        # la fuente GFX es ASCII y un acento sale como basura
        for nombre, texto in self.ino.items():
            for lineno, line in enumerate(texto.splitlines(), 1):
                code = line.split('//')[0]
                for chunk in code.split('"')[1::2]:
                    self.assertTrue(chunk.isascii(),
                                    f'{nombre}:{lineno}: literal no ASCII: {chunk!r}')

    def test_las_llaves_estan_equilibradas(self):
        for nombre, texto in self.ino.items():
            self.assertEqual(texto.count('{'), texto.count('}'),
                             f'llaves descompensadas en {nombre}')



class TestFondosDeLucha(unittest.TestCase):
    """docs/arte/fundos/*.png -> tools/sdcard/mons/fightN.bin (tools/make_fightbg.py)."""

    @classmethod
    def setUpClass(cls):
        import struct
        try:
            from PIL import Image
        except ModuleNotFoundError as exc:
            if exc.name != 'PIL':
                raise
            raise unittest.SkipTest('Pillow is required for battle background checks') from exc
        import make_fightbg
        cls.mk, cls.struct, cls.Image = make_fightbg, struct, Image

    def png(self, name):
        return os.path.join(ROOT, 'docs', 'arte', 'fundos', f'fundo_{name}.png')

    def bin(self, i):
        with open(os.path.join(ROOT, 'tools', 'sdcard', 'mons', f'fight{i}.bin'), 'rb') as fh:
            return fh.read()

    def test_son_los_ocho_y_en_el_orden_de_battle_bg_h(self):
        with open(os.path.join(ROOT, 'battle_bg.h'), encoding='utf-8') as fh:
            enum = re.search(r'enum : uint8_t \{(.*?)\};', fh.read(), re.S).group(1)
        ids = re.findall(r'BBG_([A-Z]+)', enum.split('BBG_COUNT')[0])
        # BBG_GIMNASIO / BBG_COPA en el codigo; ginasio / copa en los ficheros de arte
        esperado = ['PRADERA', 'PLAYA', 'BOSQUE', 'VOLCAN', 'MONTANA', 'NIEVE', 'GIMNASIO', 'COPA']
        self.assertEqual(ids, esperado)
        self.assertEqual([n.upper().replace('GINASIO', 'GIMNASIO') for n in self.mk.NAMES], esperado)

    def test_los_png_aprobados_son_240_indexados_opacos_de_16_colores(self):
        for n in self.mk.NAMES:
            im = self.Image.open(self.png(n))
            self.assertEqual((im.mode, im.size), ('P', (240, 240)), n)
            self.assertNotIn('transparency', im.info, n)
            self.assertLessEqual(max(im.tobytes()) + 1, 16, n)

    def test_los_bin_coinciden_con_los_png_pixel_a_pixel_en_rgb565(self):
        for i, n in enumerate(self.mk.NAMES):
            data = self.bin(i)
            self.assertEqual(len(data), 42 + 240 * 240, n)
            self.assertEqual(data, self.mk.encode(self.png(n)), f'fight{i}.bin no es lo que genera make_fightbg.py ({n})')
            magic, w, h, ncol, pad = self.struct.unpack('<4sHHBB', data[:10])
            self.assertEqual((magic, w, h, pad), (b'TPFB', 240, 240, 0), n)
            pal = self.struct.unpack('<16H', data[10:42])
            im = self.Image.open(self.png(n)).convert('RGB')
            idx = data[42:]
            for k, (r, g, b) in enumerate(zip(*[iter(im.tobytes())] * 3)):  # sin dithering: truncado de 8 a 5/6/5 bits
                self.assertEqual(pal[idx[k]], (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3), f'{n} pixel {k}')

    def test_no_se_tocan_los_fondos_regionales(self):
        for i in range(1, 10):
            with open(os.path.join(ROOT, 'tools', 'sdcard', 'mons', f'bg{i}.bin'), 'rb') as fh:
                self.assertEqual(fh.read(4), b'TPBG')


class TestBootMode(unittest.TestCase):
    """tools/boot_mode.py: escolhe o modo de boot (ota_0/1/2) escrevendo a otadata."""

    @classmethod
    def setUpClass(cls):
        spec = importlib.util.spec_from_file_location('boot_mode', os.path.join(ROOT, 'tools', 'boot_mode.py'))
        cls.bm = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(cls.bm)

    def entrada(self, seq):  # entrada real: seq, 20 bytes 0xff, estado 0xffffffff, crc
        import struct
        e = struct.pack('<I', seq) + b'\xff' * 20 + b'\xff' * 4 + struct.pack('<I', self.bm.crc_entrada(seq))
        return e + b'\xff' * (0x1000 - len(e))

    def test_crc_bate_com_a_otadata_real_da_placa(self):  # valores lidos da placa em 2026-12-02
        self.assertEqual(self.bm.crc_entrada(11), 0x28fe78fe)
        self.assertEqual(self.bm.crc_entrada(12), 0xb5294047)

    def test_slot_ativo_e_nova_otadata(self):
        ota = self.entrada(11) + self.entrada(12)
        self.assertEqual(self.bm.slot_ativo(ota, 2), 1)  # tabela antiga, 2 slots
        self.assertEqual(self.bm.slot_ativo(ota, 3), 2)  # mesma otadata com 3 slots
        for k in range(3):
            novo, setor = self.bm.nova_otadata(ota, k)
            self.assertEqual(self.bm.slot_ativo(novo), k)
            self.assertEqual(setor, 0)  # grava no setor da seq menor
            self.assertEqual(novo[0x1000:], ota[0x1000:])  # o outro setor nao muda

    def test_otadata_vazia_ou_corrompida_nao_escolhe_slot(self):
        self.assertIsNone(self.bm.slot_ativo(b'\xff' * 0x2000))
        ruim = bytearray(self.entrada(5) + self.entrada(6))
        ruim[28] ^= 1  # crc da 1a entrada errado: ela e ignorada e vale so a seq 6
        self.assertFalse(self.bm.ler_entradas(bytes(ruim))[0][1])
        self.assertEqual(self.bm.slot_ativo(bytes(ruim)), (6 - 1) % 3)

class TestPlanosDeLideres(unittest.TestCase):
    """Fase 7.12a: tools/gen_gyms.py monta los equipos rivales de los 117 lideres, sin azar."""

    @classmethod
    def setUpClass(cls):
        import gen_gyms
        cls.gg = gen_gyms
        data = json.load(open(os.path.join(TOOLS, 'gyms_data.json'), encoding='utf-8'))
        cls.regiones = {r['region']: r for r in data['regions']}

    def test_dos_corridas_dan_lo_mismo(self):
        _, a, _ = self.gg.monta_planes(self.regiones)
        _, b, _ = self.gg.monta_planes(self.regiones)
        self.assertEqual(a, b)
        self.assertEqual(len(a), 117)
        self.assertTrue(all(len(f['team']) == 3 for f in a))

    def test_lo_generado_esta_al_dia(self):
        d, filas, _ = self.gg.monta_planes(self.regiones)
        with open(os.path.join(ROOT, 'tools', 'gyms_plans.json'), encoding='utf-8') as fh:
            actual = json.load(fh)
        for f, j in zip(filas, actual['leaders']):
            self.assertEqual(j['leader'], f['leader'])
            self.assertEqual(j['plan'], f['plan'])
            self.assertEqual([m['moves'] for m in j['team']], [self.gg.saved(m['moves']) for m in f['team']])
        self.assertEqual(len(actual['leaders']), 117)
        with open(os.path.join(ROOT, 'docs', 'battle', 'lideres-planos.md'), encoding='utf-8') as fh:
            md = fh.read()
        self.assertEqual(sum(1 for ln in md.splitlines() if re.match(r'\| (G[1-8]|E[1-4]|C) \|', ln)), 117)

    def test_liga_7_13_45_equipos_sin_vagas_vacias(self):
        _, filas, curados = self.gg.monta_planes(self.regiones)
        liga = [f for f in filas if f['idx'] >= 8]
        self.assertEqual(len(liga), 45)
        for f in liga:
            reg = self.regiones[f['region']]
            original = (reg['elite_four'] + [reg['champion']])[f['idx'] - 8]['team']
            self.assertEqual(sorted(f['order']), sorted(original))  # solo cambia el orden
            self.assertEqual([m['dex'] for m in f['team']], f['order'])
            for m in f['team']:
                self.assertEqual(len(m['moves']), 4, (f['leader'], m['dex']))
        self.assertTrue(all(len(v) for v in curados.values()))

    def test_fases_8_14_de_los_9_campeones(self):
        # 8.14 (D10): cada campeon trae su fase 2 (CAMPEON_FASES): el puesto del as = mayor suma de stats base, efectos validos
        d, filas, _ = self.gg.monta_planes(self.regiones)
        champs = [f for f in filas if f['idx'] == 12]
        self.assertEqual(len(champs), 9)
        self.assertTrue(all('phase' not in f for f in filas if f['idx'] != 12))
        for f in champs:
            p = f['phase']
            self.assertEqual(p['dex'], f['order'][p['slot']])
            self.assertEqual(p['dex'], max(f['order'], key=lambda x: (sum(d.base(x)), -f['order'].index(x))))
            self.assertTrue(0 <= p['slot'] < 3 and 0 <= p['heal'] <= 50 and 0 <= p['wx'] <= 3 and 0 <= p['terrain'] <= 4)
            self.assertTrue(all(0 <= x <= 2 for x in p['stage']) and len(p['stage']) == 5)
            self.assertGreater(p['to'] + p['heal'] + p['wx'] + p['terrain'] + sum(p['stage']), 0)
            if p['to']:
                self.assertTrue(d.is_damage(p['to'] - 1))
        with open(os.path.join(ROOT, 'tools', 'gyms_plans.json'), encoding='utf-8') as fh:
            actual = json.load(fh)
        fases = [j['phase'] for j in actual['leaders'] if 'phase' in j]
        self.assertEqual(fases, [f['phase'] for f in champs])
        with open(os.path.join(ROOT, 'gyms_plans.h'), encoding='utf-8') as fh:
            h = fh.read()
        self.assertEqual(len(re.findall(r'^  \{ \d, \d+, \d+, \d+, \d, \d, \{ [\d, ]+ \} \},  // ', h, re.M)), 9)


if __name__ == '__main__':
    unittest.main(verbosity=2)
