pkg load control;
s = tf('s');
G = (0.055*24)/((0.004*s+1.2)*(0.0005*s+5e-5)+0.055*0.055);
C = 0.015 + 0.0785/s;
wn = 2*pi*20;
F = wn^2/(s^2+sqrt(2)*wn*s+wn^2);
L = C*G*F;
[gm, pm, wg, wp] = margin(L);
printf('gm_db=%.12f pm_deg=%.12f wg=%.12f wp=%.12f\n', 20*log10(gm), pm, wg, wp);
