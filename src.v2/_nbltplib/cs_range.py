from math import *

n = 10

for k in range(0,n):
	x = ldexp(0.5, k//1-3)
	z,k1 = frexp(x)
	print(f"{k:02d}: {x:10.5f} {z:10.5f} {k1+3}")

print("*")

D2B = pow(2,1/2)
D2 = [0.5, 1/D2B]
for k in range(0,n):
	x = ldexp(D2[k%2], k//2-3)
	z,k1 = frexp(x)
	print(f"{k:02d}: {x:10.5f} {z:10.5f} {k1+3}")

print("*")

D3B = pow(2,1/3)
D3 = [0.5, 1/D3B/D3B, 1/D3B]
for k in range(0,n):
	x = ldexp(D3[k%3], k//3-3)
	z,k1 = frexp(x)
	print(f"{k:02d}: {x:10.5f} {z:10.5f} {k1+3}")

print("*")

