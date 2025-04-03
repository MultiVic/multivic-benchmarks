This program is a very basic example of two vicuna cores adding arrays together.

The input are six Arrays, which are element wise added together with
```
A + 2*B + 3*C + 4*D + 5*E + 6*F
```
Both cores add half of the arrays together, with core 0 calculating (e.g., 6 Arrays)
```
((A + 2*B) + 3*C) + H
```
and core 1
```
H = (4*D + 5*E) + 6*F
```

