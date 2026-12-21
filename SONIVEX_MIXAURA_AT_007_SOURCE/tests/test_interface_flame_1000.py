# Teste geometrico da formula usada em PluginEditor.cpp.
# 1000 quadros a 60 Hz; nao valida rasterizacao, FPS real ou percepcao visual.
import math
TAU = 2.0 * math.pi
radius = 210.0 * 0.405
max_radius = 210.0 * 0.5
for frame in range(1000):
    seconds = frame / 60.0
    phase = seconds * 0.62
    for layer in range(3):
        layer_phase = phase * (0.88 + 0.11 * layer) + layer * 1.73
        base_radius = radius + layer * 2.0
        amplitude = 2.2 + layer * 1.25
        for i in range(145):
            angle = TAU * i / 144.0
            drift = angle - layer_phase
            broad = math.sin(drift * 5.0 + 0.42 * math.sin(drift * 2.0 - layer_phase * 0.21))
            tongues = math.sin(drift * 11.0 + 0.72 * math.sin(drift * 3.0 + layer_phase * 0.31))
            fine = math.sin(drift * 19.0 - 0.63 * math.sin(drift * 7.0 - layer_phase * 0.17))
            slow = math.sin(drift * 2.0 - layer_phase * 0.43)
            asymmetry = math.sin(angle * 1.7 + layer_phase * 0.13)
            height = amplitude * (0.48 + 0.23*broad + 0.16*tongues + 0.08*fine + 0.05*slow + 0.035*asymmetry)
            r = base_radius + height
            assert math.isfinite(r) and 0.0 < r < max_radius
    for i in range(36):
        base_angle = TAU * i / 36.0
        angle = base_angle + phase * 0.22
        modulation = 0.5 + 0.5 * math.sin(base_angle*5.0-phase*0.73) * math.sin(base_angle*3.0+phase*0.29)
        length = 2.0 + 3.2 * modulation
        assert math.isfinite(angle) and 2.0 <= length <= 5.2
print('PASS: 1000 frames at 60 Hz; 435000 ring samples; finite geometry inside dial')
