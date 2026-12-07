#!/bin/bash

gshare=--gshare:13
tournament=--tournament:9:10:10
custom=--custom
type=(${gshare} ${tournament} ${custom})

for trace in ../traces/*; do
   # echo $trace
   rates=""
        for i in {0..2}; do
                #echo ${type[$i]}
                file=${trace##*/}
                # echo $file
                
                rate=$(grep Misprediction "tests/$file-${type[$i]}.txt")
                rate=${rate#*:}
                # rates=$(cat "$rates" "$rate")
                echo ${rate} ${type[$i]} "for" $file
        done
done