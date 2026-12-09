"""Inside RISC-V GDB: source this file, then q43-run DATA HOST_LIBRARY OUTPUT."""
import ctypes as C
import os
import struct
import gdb


class Command(C.Structure):
    _fields_ = [(name, C.c_uint32) for name in ("word", "line", "count")]


class Page(C.Structure):
    _fields_ = [(name, C.c_uint32) for name in ("obj", "line", "count", "read", "write")]


Callback = C.CFUNCTYPE(C.c_int, C.c_void_p, C.c_uint32, C.POINTER(Page),
                       C.c_uint32, C.POINTER(Command), C.c_uint32)


def address(name):
    return int(gdb.parse_and_eval("(unsigned long)&" + name))


class Q43Run(gdb.Command):
    """Stream the fixed Q43 graph through stopped Nexus-AM target RAM and check Golden."""

    def __init__(self):
        super().__init__("q43-run", gdb.COMMAND_USER)

    def invoke(self, args, from_tty):
        argv = gdb.string_to_argv(args)
        if len(argv) != 3:
            raise gdb.GdbError("q43-run DATA HOST_LIBRARY NEW_OUTPUT")
        data, library, output = map(os.path.abspath, argv)
        stream = C.CDLL(library).q43_stream
        stream.argtypes = [C.c_char_p, C.c_void_p, Callback]
        stream.restype = C.c_int
        libc = C.CDLL(None)
        libc.fdopen.argtypes = [C.c_int, C.c_char_p]
        libc.fdopen.restype = C.c_void_p
        libc.fclose.argtypes = [C.c_void_p]
        inferior = gdb.selected_inferior()
        base = int(gdb.parse_and_eval("*(unsigned long long *)&q43_ddr_base"))
        ctrl, commands, entry = map(address, ("q43_control", "q43_commands", "q43_exchange"))
        guard = 64 * 256
        stops = []

        def at_exchange():
            if int(gdb.parse_and_eval("$pc")) != entry:
                raise RuntimeError("target stopped outside q43_exchange")

        @Callback
        def run(raw, lines, pages, np, cmds, nc):
            try:
                if nc > 8192 or lines + 64 > 120000:
                    raise ValueError("tile exceeds the native target capacity")
                size = lines * 256 + guard
                before = C.string_at(raw, size)
                inferior.write_memory(base, before)
                inferior.write_memory(commands, C.string_at(cmds, nc * C.sizeof(Command)))
                inferior.write_memory(ctrl, struct.pack("<4I", 1, lines, nc, 0))
                gdb.execute("continue", to_string=True)
                at_exchange()
                if struct.unpack("<I", inferior.read_memory(ctrl + 12, 4))[0]:
                    raise RuntimeError("native HPU IRQ, window or instruction failure")
                result = bytes(inferior.read_memory(base, size))
                if result[-guard:] != before[-guard:]:
                    raise RuntimeError("tile guard differs")
                for i in range(np):
                    page = pages[i]
                    start, length = page.line * 256, page.count * 256
                    content = result[start:start+length]
                    if page.write:
                        C.memmove(raw + start, content, length)
                    elif content != before[start:start+length]:
                        raise RuntimeError("read-only tile page differs")
                return 0
            except BaseException as error:
                stops.append(str(error))
                return 1

        at_exchange()
        fd = os.open(output, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        file = libc.fdopen(fd, b"wb")
        if not file:
            os.close(fd)
            raise gdb.GdbError("cannot open output stream")
        try:
            rc = stream(os.fsencode(data), file, run)
        finally:
            close_rc = libc.fclose(file)
        if rc or close_rc or stops or os.stat(output).st_size != 48 * 65536 * 4:
            raise gdb.GdbError("Q43 stream failed " + " ".join(stops))
        inferior.write_memory(ctrl, struct.pack("<4I", 2, 0, 0, 0))
        gdb.write("All Q43 Golden checkpoints matched. Continue to return from the target.\n")


Q43Run()
