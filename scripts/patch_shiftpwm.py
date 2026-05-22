Import("env")
import os
p = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"),
                 "ShiftPWM/boards/LED Matrix/ShiftMatrixPWM/CShiftMatrixPWM.cpp")
if os.path.exists(p):
    s = open(p).read().replace("<WProgram.h>", "<Arduino.h>")
    open(p, "w").write(s)
