# AI Rescue Robots

## Build and run

From the repository root, compile the C++ source files and run the simulation
with the provided scenario:

```sh
clang++ -std=c++17 src/*.cpp -o sim
./sim data/scenario_provided.txt
```

You can replace `data/scenario_provided.txt` with another scenario file.

## Clean

Remove the compiled executable:

```sh
rm -f sim
```
