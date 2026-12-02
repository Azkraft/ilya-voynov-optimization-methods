% Lab 6, variant 7. Requires MATLAB Optimization Toolbox.
R = [2 3 2; 3 1 2; 5 2 1; 2 1 3];
A = R ./ sum(R,1);
b = [400;250;350;100];
c = [120;100;150];
options = optimoptions('linprog','Display','none');
[x, negative_value, flag, ~, lambda] = linprog(-c,A,b,[],[],zeros(3,1),[],options);
assert(flag == 1);
y = lambda.ineqlin;
disp(table(x,'VariableNames',{'Production'}));
fprintf('Revenue: %.10f\n', -negative_value);
disp(table(b-A*x,y,'VariableNames',{'Slack','ShadowPrice'}));
changes = [diag(b*.1); -diag(b*.1); 0 0 0 50; 0 0 -110 0];
for i = 1:size(changes,1)
    delta = changes(i,:)';
    [~, new_cost, ok] = linprog(-c,A,b+delta,[],[],zeros(3,1),[],options);
    assert(ok == 1);
    fprintf('%2d: actual %+10.2f, predicted %+10.2f\n', ...
        i, -new_cost + negative_value, y'*delta);
end
