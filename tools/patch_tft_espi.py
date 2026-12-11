



Import("env")
import os

MARK = "// smartpot-c3-fix"
OLD = """  #ifndef REG_SPI_BASE
    #define REG_SPI_BASE(i) DR_REG_SPI2_BASE
  #endif"""
NEW = """  #undef REG_SPI_BASE  """ + MARK + """
  #define REG_SPI_BASE(i) DR_REG_SPI2_BASE"""

path = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"),
                    "TFT_eSPI", "Processors", "TFT_eSPI_ESP32_C3.h")
if os.path.isfile(path):
    src = open(path, encoding="utf-8").read()
    if MARK not in src:
        if OLD in src:
            open(path, "w", encoding="utf-8").write(src.replace(OLD, NEW))
            print("TFT_eSPI: исправление для ESP32-C3 применено")
        else:
            print("TFT_eSPI: ВНИМАНИЕ — не найден блок для исправления, проверьте версию библиотеки")
