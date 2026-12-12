# Polynomial Multiplication Using MPI

## 1. Algorithms

Two polynomial multiplication algorithms were implemented.

The first one is the regular multiplication algorithm. It multiplies every coefficient of the first polynomial with every coefficient of the second polynomial and adds the result to the corresponding position. Its time complexity is \(O(n^2)\).

The second algorithm is Karatsuba multiplication. It splits the polynomials into smaller parts and uses three multiplications instead of four. It repeats this process recursively until the polynomial size is small enough, when regular multiplication is used. Its time complexity is approximately \(O(n^{1.585})\).

## 2. Distribution and Communication

For both MPI implementations, process 0 generates the two input polynomials and sends them to all other processes using `MPI_Bcast`.

In regular multiplication, the result polynomial is divided into smaller ranges of coefficients. Each process calculates its assigned range. At the end, process 0 collects the results using `MPI_Gatherv`.

In Karatsuba multiplication, the three main multiplication operations are distributed between the available processes. Each process calculates its assigned operations, and their results are combined using `MPI_Reduce`. Process 0 then reconstructs the final polynomial.

## 3. Performance Measurements

The programs were tested in Release mode with polynomial sizes of 1000, 2000, 4000 and 8000 coefficients. For the MPI versions, 1, 2 and 4 processes were used. Each MPI configuration was executed three times, and the median execution time was recorded.

All tests passed the correctness check.

Execution times are in milliseconds:

### Sequential regular multiplication

| Size | Time |
|---:|---:|
| 1000 | 0.431 |
| 2000 | 1.300 |
| 4000 | 4.889 |
| 8000 | 19.658 |

### MPI regular multiplication

| Size | 1 process | 2 processes | 4 processes |
|---:|---:|---:|---:|
| 1000 | 0.410 | 0.163 | 0.109 |
| 2000 | 1.074 | 0.557 | 0.406 |
| 4000 | 4.334 | 2.214 | 1.732 |
| 8000 | 17.569 | 9.046 | 7.230 |

### MPI Karatsuba multiplication

| Size | 1 process | 2 processes | 4 processes |
|---:|---:|---:|---:|
| 1000 | 0.217 | 0.149 | 0.118 |
| 2000 | 0.579 | 0.357 | 0.216 |
| 4000 | 1.229 | 0.874 | 0.903 |
| 8000 | 3.679 | 2.500 | 1.568 |

The results show that using more processes generally reduces execution time. Karatsuba is also faster than regular multiplication, especially for larger polynomials. The best result was obtained with Karatsuba and 4 processes for 8000 coefficients, with an execution time of approximately 1.57 ms.
