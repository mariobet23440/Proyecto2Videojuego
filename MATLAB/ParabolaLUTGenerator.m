%{
Parabola LUT Generator
Made By: Mario Betancourt (23440)
Descripción: Genera una LUT de la altura de un objeto en tiro vertical.
%}

clear; clc; clf;

% PARÁMETROS DE GRÁFICA
samples = 128;                  % Número de muestras
range = 3;                      % Rango de gráfica
delta_x = range/samples;        % Muestras sobre el rango

% RESOLUCIÓN
resolution = 16;

% VECTORES
x = 0:delta_x:range;
y = x-x.^2;

y_digital = round(y * 2^resolution);

figure(1);
stem(x,y);


