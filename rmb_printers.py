import gdb

class RmbPrinter:
    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            value = int(self.val['value'])
            sign = '-' if value < 0 else ''
            abs_val = abs(value)
            yuan = abs_val // 100
            fen = abs_val % 100
            return f'{sign}{yuan}.{fen:02d}'
        except:
            return "<?>"

def lookup_rmb(val):
    type_name = str(val.type)
    if type_name in ('Rmb', 'struct Rmb'):
        return RmbPrinter(val)
    return None

def register_rmb_printers(objfile):
    """向指定的 objfile 注册 Rmb Pretty Printer"""
    gdb.printing.register_pretty_printer(objfile, lookup_rmb)

# 当脚本被 source 时自动执行，注册到当前 objfile
register_rmb_printers(gdb.current_objfile())