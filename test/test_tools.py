#!/usr/bin/env python3
"""Tests de las herramientas del taller (tools/) y de los ficheros generados.

  python3 test/test_tools.py
"""
import importlib.util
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
        for name in sorted(f for f in os.listdir(TOOLS) if f.endswith('.py')):
            path = os.path.join(TOOLS, name)
            if not os.access(path, os.X_OK):
                continue
            with open(path) as fh:
                self.assertTrue(fh.readline().startswith('#!'),
                                f'{name} es ejecutable pero no tiene shebang')


class TestDexData(unittest.TestCase):
    """Invariantes de la fuente de datos de la Pokedex."""

    @classmethod
    def setUpClass(cls):
        from dex_data import DEX, TYPE_ACCENTS, CLASSIC, RARE, LEGENDARY, SLUGS
        from dex_stats import BASE_STATS
        from dex_names import LOCAL_NAMES
        cls.DEX, cls.ACCENTS, cls.CLASSIC = DEX, TYPE_ACCENTS, CLASSIC
        cls.RARE, cls.LEGENDARY, cls.SLUGS = RARE, LEGENDARY, SLUGS
        cls.STATS, cls.NAMES = BASE_STATS, LOCAL_NAMES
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

    def test_los_nombres_traducidos_cuadran_con_su_fuente(self):
        # zh, ja y ko van en UTF-8 con una fuente U8g2, asi que el limite util son
        # CARACTERES, no bytes (cada hanzi, kana o hangul ocupa 3). es, fr, de e it
        # van con la fuente GFX como los ingleses: ASCII en mayusculas, y solo si
        # no son como el ingles (los iguales caen al de DEX_TBL).
        for num, langs in self.NAMES.items():
            self.assertIn(num, self.byNum, f'nombre traducido de una especie inexistente: {num}')
            for lang, name in langs.items():
                self.assertIn(lang, ('zh', 'es', 'fr', 'de', 'it', 'ja', 'ko'), f'idioma inesperado: {lang}')
                self.assertTrue(name, f'{num} {lang} vacio')
                if lang in ('zh', 'ja', 'ko'):
                    self.assertLessEqual(len(name), 8, f'{num} {lang} no cabe en pantalla: {name}')
                    self.assertFalse(name.isascii(), f'{num} {lang} sin caracteres propios: {name}')
                    continue
                self.assertTrue(name.isascii(), f'{num} {lang} no es ASCII: {name}')
                self.assertEqual(name, name.upper(), f'{num} {lang} lleva minusculas: {name}')
                self.assertLessEqual(len(name), 12, f'{num} {lang} no cabe en pantalla: {name}')
                self.assertNotEqual(name, self.byNum[num][2], f'{num} {lang} es como el ingles: sobra')
        # los japoneses y coreanos estan todos; frances y aleman casi
        for lang, minimo in (('zh', 1025), ('ja', 1025), ('ko', 1025), ('fr', 800), ('de', 800)):
            self.assertGreaterEqual(sum(lang in v for v in self.NAMES.values()), minimo, lang)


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
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            os.mkdir(os.path.join(tmp, 'tools'))
            for f in ('gen_gyms.py', 'gyms_data.json'):
                shutil.copy(os.path.join(TOOLS, f), os.path.join(tmp, 'tools'))
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_gyms.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_gyms.py fallo:\n{r.stderr}')
            with open(os.path.join(tmp, 'gyms.h'), 'rb') as a, open(os.path.join(ROOT, 'gyms.h'), 'rb') as b:
                self.assertEqual(a.read(), b.read(), 'gyms.h no coincide con lo que genera tools/gen_gyms.py '
                                 '(vuelve a generarlo en vez de editarlo a mano)')

    def test_los_nombres_de_gyms_van_como_los_pinta_su_fuente(self):
        # latino: la 5x7 (CP437, un byte por letra, acentos en octal); chino, japones y
        # coreano: U8g2 en UTF-8
        import test_i18n_formats as fmt
        for lang, partes in nombres_gyms().items():
            for parte, lits in partes.items():
                for lit in lits:
                    if lit is None:
                        continue
                    data = fmt.literal_bytes(lit)
                    with self.subTest(idioma=lang, parte=parte, nombre=lit):
                        if lang in fmt.CJK:
                            try:
                                data.decode('utf-8')
                            except UnicodeDecodeError as e:
                                self.fail(f'{lang} {lit}: no es UTF-8 ({e})')
                        else:
                            self.assertTrue(lit.isascii(), f'{lang} {lit}: los acentos van en octal (CP437)')
                            self.assertFalse(fmt.utf8_multibyte(data), f'{lang} {lit}: parece UTF-8')
                            self.assertTrue(all(b <= 0xA5 for b in data),  # 0x80-0xA5: las letras con acento
                                            f'{lang} {lit}: lleva bytes que no son letras de CP437')

    def test_los_ficheros_generados_avisan_de_que_lo_son(self):
        for name in ('dex.h', 'species.h', 'zhfont.h', 'website/lib/megas.ts', 'battle_data.h'):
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



class TestChinoEnLaFuente(unittest.TestCase):
    """Todo el chino, japones y coreano que se pinta esta en la fuente recortada (zhfont.h).

    Arduino_GFX no dibuja nada si falta el glifo (ni avanza el cursor), asi que
    un caracter que no este en la fuente desapareceria sin avisar. La fuente
    lleva solo lo que se usa: al cambiar un texto o un nombre hay que
    regenerarla con tools/make_zh_font.py, y este test avisa si se olvida.
    """

    def test_textos_y_nombres_chinos_estan_en_la_fuente(self):
        import make_zh_font

        with open(os.path.join(ROOT, 'tools', 'zh_font_chars.txt'), encoding='utf-8') as fh:
            en_fuente = set(fh.read().strip())
        usados = {chr(c) for c in make_zh_font.used_chars()}
        self.assertTrue(usados)
        faltan = ''.join(sorted(usados - en_fuente))
        self.assertFalse(faltan, f'faltan en la fuente (python3 tools/make_zh_font.py <bdf>): {faltan}')
        self.assertIn('椪', en_fuente)  # el de Ogerpon, que GB2312 no tenia
        for c in 'ピカチュウ피카츄♀':  # kana, hangul y el de Nidoran
            self.assertIn(c, en_fuente)

    def test_el_codificador_de_fuentes_lee_lo_que_escribe(self):
        import make_zh_font as m

        # glifos de mentira: un cuadrado, una cruz, uno vacio (espacio) y uno unicode
        cuadro = [[1] * 6 for _ in range(6)]
        cruz = [[1 if r == 3 or c == 3 else 0 for c in range(7)] for r in range(7)]
        glifos = {32: (0, 0, 0, 0, 4, []), 65: (6, 6, 1, 0, 8, cuadro), 103: (7, 7, 0, -2, 8, cruz),
                  0x4E2D: (7, 7, 0, -1, 9, cruz), 0x692A: (6, 6, 2, 1, 10, cuadro)}
        fuente = m.build_font(glifos)
        for c, g in glifos.items():
            self.assertEqual(m.decode_font(fuente, c), g, chr(c))
        self.assertIsNone(m.decode_font(fuente, 0x4E00))


class TestBuffersDeTexto(unittest.TestCase):
    """Cada snprintf(buf, sizeof(buf), T(S_x), ...) cabe en su buffer en TODOS los idiomas.

    Los buffers se dimensionaron cuando toda cadena era de un byte por
    caracter. En UTF-8 un kana o una silaba hangul ocupan 3, y snprintf corta
    en silencio: a veces se pierden cifras ("きろく 2" por "きろく 219") y a
    veces corta a mitad de un caracter, que la fuente ya no sabe dibujar. No lo
    avisa ni el compilador ni la pantalla, asi que se comprueba aqui con el
    peor caso de cada argumento segun su tipo:

      %u / %d  -> 5 cifras (todos los argumentos son de 16 bits o menos)
      %lu      -> 10 cifras
      %s       -> lo que declare ARGS_S; un %s sin declarar hace fallar el
                  test, para que quien lo anada piense cuanto puede ocupar
    """

    ARGS_S = {  # que puede llegar por cada %s, en orden
        'S_NAME_FMT': ('estrella', 'nombre_o_apodo'),
        'S_ROUTE_ROW_FMT': ('region',),
        'S_CUP_TITLE_FMT': ('region',),
        'S_RELEASE_FMT': ('nombre',),
        'S_FAREWELL_BTN': ('nombre_o_apodo',),
        'S_RUNAWAY_BTN': ('nombre_o_apodo',),
        'S_REGION_DONE_FMT': ('region',),
        'S_VISIT_FMT': ('nombre_o_apodo',),
        'S_HOL_BIRTHDAY': ('dueño',),
        'S_SAY_LOVE': ('dueño',),
        'S_VS_FMT': ('nombre', 'nombre'),  # los dos rivales del sports day
        'S_GYMS_TITLE_FMT': ('region',),
        'S_ROUND_FMT': ('lider',),        # lider de gimnasio o de la liga (gyms.h)
        'S_GOT_BADGE_FMT': ('medalla_gym',),
        'S_ALSO_GOT_FMT': ('objeto',),
        'S_GOOD_AT_FMT': ('prueba', 'prueba'),  # las dos pruebas del torneo en que destaca
        'S_SHINY_NOW_FMT': ('nombre_o_apodo',),      # caramelo shiny (shop.ino)
        'S_MEGA_NAME_FMT': ('nombre_o_apodo', 'mega_tag'),  # la ficha de la granja (farm_ui.ino)
        'S_IDLE_ROUTE_FMT': ('region',),          # relatorio idle (idle_ui.ino)
        'S_IDLE_ROUTE_ELSE_FMT': ('region',),     # boton ruta en otra region (gyms.ino)
        'S_TEAM_JOINED_FMT': ('nombre',),         # celebracion de recluta/trio (team_ui.ino)
        'S_DOJO_UP_FMT': ('atributo',),           # Lazer (lazer_ui.ino): FOR/RES/VEL
        'S_QUIZ_WAS_FMT': ('nombre',),
        'S_COOK_DONE_FMT': ('comida',),           # MEAL_NAME (fun.ino)
        'S_SAFARI_WON_FMT': ('nombre',),
    }
    CIFRAS = {'u': 5, 'd': 5, 'lu': 10}
    ESPEC = re.compile(r'%0?\d*(lu|u|d|s)')

    @classmethod
    def setUpClass(cls):
        import test_i18n_formats as fmt
        from dex_data import DEX
        from dex_names import LOCAL_NAMES

        def leer(nombre):
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                return fh.read()

        cls.LANGS = fmt.LANGS
        cuerpo = re.search(r'enum\s+StrId[^{]*\{(.*?)\}', leer('i18n.h'), re.S).group(1)
        ids = re.findall(r'\b(S_[A-Z0-9_]+)\b', cuerpo)
        filas = fmt.extract_table(leer('i18n.cpp'), 'STRINGS', len(cls.LANGS))
        # nullptr (sin traducir) es el ingles, que es lo que pinta T()
        en = filas[cls.LANGS.index('EN')]
        cls.LIT = {sid: [fila[k] if fila[k] is not None else en[k] for fila in filas]
                   for k, sid in enumerate(ids)}
        cls.ino = {f: leer(f).splitlines() for f in sorted(os.listdir(ROOT)) if f.endswith('.ino')}
        cls.APODO = int(re.search(r'char\s+nick\[(\d+)\]', leer('pet.h')).group(1)) - 1
        cls.DUENO = int(re.search(r'sizeof\(OWNER_NAME\)\s*<=\s*(\d+)', leer('config.h')).group(1)) - 1
        # gyms.h: nombres de lideres (y de la liga) y de medallas en cada idioma; el que
        # falta sale en ingles (gymLeaderName...)
        gym = nombres_gyms()

        def mas_largo(lang, *partes):
            return max(len(fmt.literal_bytes(loc or en)) for p in partes
                       for loc, en in zip(gym[lang][p], gym['EN'][p]))

        cls.GYM = {}
        for lang in cls.LANGS:
            cls.GYM[('lider', lang)] = mas_largo(lang, 'leader', 'league')
            cls.GYM[('medalla_gym', lang)] = mas_largo(lang, 'badge')
        cuerpo_items = re.search(r'StrId\s+ITEM_NAME\[\w+\]\s*=\s*\{(.*?)\}', leer('TamaPoke.ino'), re.S).group(1)
        cls.ITEMS = re.findall(r'\b(S_[A-Z0-9_]+)\b', cuerpo_items)
        base = max(len(row[2].encode()) for row in DEX)
        cls.NOMBRE = {}
        for lang in cls.LANGS:
            propios = [n[lang.lower()] for n in LOCAL_NAMES.values() if lang.lower() in n]
            cls.NOMBRE[lang] = max([base] + [len(n.encode('utf-8')) for n in propios])

    @staticmethod
    def bytes_literal(literal):
        """Bytes que ocupa en memoria un literal C escrito como en el fuente."""
        cuerpo = literal[1:-1].encode('utf-8')
        n = i = 0
        while i < len(cuerpo):
            if cuerpo[i] == 0x5C:  # barra invertida: \ooo octal, o \n \" \\ ...
                j = i + 1
                while j < len(cuerpo) and j < i + 4 and 0x30 <= cuerpo[j] <= 0x37:
                    j += 1
                i = j if j > i + 1 else i + 2
            else:
                i += 1
            n += 1
        return n

    def peor_caso(self, sid, li):
        lang, lit = self.LANGS[li], self.LIT[sid][li]
        total = self.bytes_literal(lit) + 1  # + terminador
        pendientes = list(self.ARGS_S.get(sid, ()))
        for m in self.ESPEC.finditer(lit):
            total -= len(m.group(0))
            if m.group(1) != 's':
                total += self.CIFRAS[m.group(1)]
                continue
            self.assertTrue(pendientes, f'{sid}: tiene un %s sin declarar en ARGS_S')
            arg = pendientes.pop(0)
            if arg == 'estrella':
                total += 1
            elif arg == 'nombre':
                total += self.NOMBRE[lang]
            elif arg == 'nombre_o_apodo':
                total += max(self.NOMBRE[lang], self.APODO)
            elif arg == 'dueño':  # OWNER_NAME (config.h, con su tope)
                total += self.DUENO
            elif arg == 'nombre_o_dueño':
                total += max(self.NOMBRE[lang], self.DUENO)
            elif arg == 'prueba_o_lider':
                total += max(max(self.bytes_literal(v[li]) for k, v in self.LIT.items() if k.startswith('S_EV_')),
                             self.GYM[('lider', lang)])
            elif arg == 'region':
                total += max(self.bytes_literal(self.LIT[f'S_REGION_{k}'][li]) for k in range(1, 10))
            elif arg in ('lider', 'medalla_gym'):
                total += self.GYM[(arg, lang)]
            elif arg == 'prueba':
                total += max(self.bytes_literal(v[li]) for k, v in self.LIT.items() if k.startswith('S_EV_'))
            elif arg == 'objeto':
                total += max(self.bytes_literal(self.LIT[s][li]) for s in self.ITEMS)
            elif arg == 'atributo':
                total += max(self.bytes_literal(self.LIT[s][li]) for s in ('S_STAT_ATK', 'S_STAT_DEF', 'S_STAT_SPE'))
            elif arg == 'comida':
                total += max(self.bytes_literal(self.LIT[s][li]) for s in ('S_MEAL_ATK', 'S_MEAL_DEF', 'S_MEAL_SPE', 'S_MEAL_ALL'))
            elif arg == 'mega_tag':  # " X" / " Y" (tag[4])
                total += 3
        return total

    def test_cada_texto_formateado_cabe_en_su_buffer_en_todos_los_idiomas(self):
        llamada = re.compile(r'snprintf\((\w+),\s*sizeof\(\1\),\s*T\((S_[A-Z0-9_]+)\)')
        revisadas = 0
        for fichero, lineas in self.ino.items():
            for n, linea in enumerate(lineas, 1):
                m = llamada.search(linea.split('//')[0])
                if not m:
                    continue
                var, sid = m.groups()
                tam = next((int(d.group(1)) for k in range(n - 2, -1, -1)
                            for d in [re.search(r'\bchar\s+(?:\w+\s*\[\d+\]\s*,\s*)*' + var + r'\s*\[(\d+)\]', lineas[k])]
                            if d), None)
                if tam is None:  # buffer global: esta en el principal, que va delante
                    tam = next((int(d.group(1)) for l in self.ino['TamaPoke.ino']
                                for d in [re.match(r'char\s+' + var + r'\s*\[(\d+)\]', l)] if d), None)
                self.assertIsNotNone(tam, f'{fichero}:{n}: no encuentro la declaracion de {var}')
                revisadas += 1
                for li, lang in enumerate(self.LANGS):
                    with self.subTest(fichero=fichero, linea=n, id=sid, idioma=lang):
                        peor = self.peor_caso(sid, li)
                        self.assertLessEqual(
                            peor, tam,
                            f'{fichero}:{n}: {var}[{tam}] con {sid} en {lang} necesita {peor} bytes')
        self.assertGreater(revisadas, 10, 'el patron de snprintf ya no encuentra las llamadas')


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

if __name__ == '__main__':
    unittest.main(verbosity=2)
