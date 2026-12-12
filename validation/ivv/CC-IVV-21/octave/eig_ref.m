pkg load control
R = 0.5; L = 0.002; kp = 0.5; ki = 300;
A = [-(R+kp)/L, 1/L; -ki, 0];
B = [kp/L; ki];
C = [1 0];
sys = ss(A, B, C, 0);
hs = [1e-4 2e-4 5e-4 1e-3];
fid = fopen('eig_ref.txt', 'w');
for k = 1:numel(hs)
  d = c2d(sys, hs(k));
  e = eig(d.A);
  fprintf(fid, '%.17g %.17g %.17g %.17g\n', hs(k), abs(e(1)), abs(e(2)), max(abs(e)));
end
fclose(fid);
printf('ok\n');
