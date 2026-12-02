% MATLAB / GNU Octave, laboratory work 4, variant 7.
[X,Y] = meshgrid(linspace(-2.5,2.5,151));
F = -X.^2 .* exp(1-X.^2-(X-Y).^2);
figure;
surf(X,Y,F,'EdgeColor','none');
xlabel('x_1'); ylabel('x_2'); zlabel('f');
hold on;
plot3([-1,1],[-1,1],[-1,-1],'ro','MarkerFaceColor','r');
grid on;
