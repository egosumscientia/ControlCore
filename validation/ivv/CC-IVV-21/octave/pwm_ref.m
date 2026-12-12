% CC-IVV-21.5 reference: SPWM, six-step and SVM computed independently.
theta = linspace(0, 2*pi, 24)(1:end-1);
m = 0.8;
d = zeros(numel(theta), 3);
for k = 1:3
  d(:,k) = 0.5 + 0.5*m*cos(theta(:) - 2*pi*(k-1)/3);
end
high = [1 1 2 2 3 3];
low  = [2 3 3 1 1 2];
s = zeros(numel(theta), 3);
for i = 1:numel(theta)
  sector = mod(floor(theta(i)/(pi/3)), 6) + 1;
  level = [0 0 0];
  level(high(sector)) = 1;
  level(low(sector)) = -1;
  s(i,:) = 0.5 + 0.5*level;
end
alpha = [-12 -5 0 5 12 20 -20 3];
beta  = [ 0  8 12 -9 -3  0   4 15];
bus = 24;
mi = zeros(numel(alpha),1); ang = zeros(numel(alpha),1);
for i = 1:numel(alpha)
  ang(i) = atan2(beta(i), alpha(i));
  mi(i) = hypot(alpha(i), beta(i)) / (bus/2);
end
M = [theta(:), d, s];
S = [alpha(:), beta(:), mi, ang];
dlmwrite('pwm_ref.txt', M, 'precision', '%.17g', 'delimiter', ' ');
dlmwrite('svm_ref.txt', S, 'precision', '%.17g', 'delimiter', ' ');
printf('wrote %d and %d rows\n', rows(M), rows(S));
