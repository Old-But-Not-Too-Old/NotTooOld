"""Fabrique de fichiers .syx synthetiques pour les tests (aucun contenu Yamaha)."""
import os


def make_bank_data(names, seed=1):
    """4096 octets : 32 voix de 128 octets, nom aux octets 118..127, reste deterministe."""
    assert len(names) == 32
    out = bytearray()
    for i, nm in enumerate(names):
        voice = bytearray(((seed * 31 + i * 7 + j * 13) % 100) for j in range(128))
        raw = nm.encode('latin-1')[:10].ljust(10, b' ')
        voice[118:128] = raw
        out += voice
    return bytes(out)


def sysex_wrap(data, bad_checksum=False):
    cs = (-sum(data)) & 0x7F
    if bad_checksum:
        cs = (cs + 1) & 0x7F
    return bytes([0xF0, 0x43, 0x00, 0x09, 0x20, 0x00]) + data + bytes([cs, 0xF7])


def names_for(prefix):
    return ["%s%02d" % (prefix, i + 1) for i in range(32)]


def write_all(directory):
    os.makedirs(directory, exist_ok=True)

    def w(name, content):
        with open(os.path.join(directory, name), 'wb') as f:
            f.write(content)

    tricky = names_for("T")
    tricky[0] = 'A??/B'            # trigraphe potentiel
    tricky[1] = 'Q"uote\\'         # guillemet et antislash final
    tricky[2] = 'ctl\x01\x02x'     # caracteres de controle -> espaces
    tricky[3] = ''                 # nom vide

    w('01_first.syx', make_bank_data(names_for("F"), 1))                       # brut 4096
    w('02_second.syx', sysex_wrap(make_bank_data(names_for("S"), 2)))          # 4104
    w('10_tricky.syx', sysex_wrap(make_bank_data(tricky, 3)))
    w('alpha.syx', sysex_wrap(make_bank_data(names_for("A"), 4), bad_checksum=True))
    w('multi.syx', sysex_wrap(make_bank_data(names_for("M"), 5))
      + sysex_wrap(make_bank_data(names_for("N"), 6)))                         # 2 banques
    w('bad_size.syx', b'\xF0\x43\x00\x09\x20\x00' + b'\x00' * 100)             # ignore
    w('notes.txt', b'pas un syx')                                              # ignore
    w('highbyte.syx', bytes([0x80]) + b'\x00' * 4095)                          # ignore (>0x7F)
