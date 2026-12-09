#!/bin/bash

static=--static
gshare=--gshare:13
tournament=--tournament:9:10:10
custom=--custom:
type=(${static} ${gshare} ${tournament} ${custom})

make 

for trace in ../traces/*; do
   # echo $trace
        for i in {10..100..10}; do
                #echo ${type[$i]}
                file=${trace##*/}
                # echo $file
                
                (bunzip2 -kc $trace | ./predictor --custom:$i > "tests/$file-custom--threshold=$i.txt")&
        done
done