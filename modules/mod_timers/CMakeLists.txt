# The engine (the timers from a clock) is in bgdcore: core/bgdcore/src/proc.
bennugd_module (mod_timers SOURCES mod_timers.c LINK ${BENNUGD_SDL3_TARGET} bgdcore bgdrtm)
