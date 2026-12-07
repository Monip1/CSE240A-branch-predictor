#!/bin/bash

gshare=--gshare:13
tournament=--tournament:9:10:10
custom=--custom
type=(${gshare} ${tournament} ${custom})

for trace in ../traces/*; do
   # echo $trace
        for i in {0..2}; do
                #echo ${type[$i]}
                file=${trace##*/}
                # echo $file
                (bunzip2 -kc $trace | ./predictor ${type[$i]} > "tests/$file-${type[$i]}.txt")&
        done
done