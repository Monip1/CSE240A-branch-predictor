#!/bin/bash

static=--static
gshare=--gshare:13
tournament=--tournament:9:10:10
custom=--custom:20
type=(${static} ${gshare} ${tournament} ${custom})

make 

for trace in ../traces/*; do
   # echo $trace
        for i in {0..3}; do
                #echo ${type[$i]}
                file=${trace##*/}
                # echo $file
                (bunzip2 -kc $trace | ./predictor ${type[$i]} > "tests/$file-${type[$i]}.txt")&
        done
done
