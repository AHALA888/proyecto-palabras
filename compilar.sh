gcc -O2 -o ./compilados/grupopal grupopal_s.c fun_s.c -lm
gcc -O2 -fopenmp -o ./compilados/grupopal_p grupopal_s_p.c fun_s_p.c -lm
