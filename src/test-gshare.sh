#!/bin/bash

static=--static
gshare=--gshare:13
tournament=--tournament:9:10:10
custom=--custom:
type=(${static} ${gshare} ${tournament} ${custom})

make 

for trace in ../traces/*; do
   # echo $trace
        for i in {0..13}; do
                #echo ${type[$i]}
                file=${trace##*/}
                # echo $file
                
                (bunzip2 -kc $trace | ./predictor --gshare:$i > "tests/$file-gshare--history=$i.txt")&
        done
done