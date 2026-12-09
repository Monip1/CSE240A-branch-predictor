#!/bin/bash

static=--static
gshare=--gshare:13
tournament=--tournament:9:10:10
custom=--custom:73
type=(${static} ${gshare} ${tournament} ${custom})

for trace in ../traces/*; do
   # echo $trace
   rates=""
        for i in {10..100..10}; do
                #echo ${type[$i]}
                file=${trace##*/}
                # echo $file
                
                rate=$(grep Misprediction "tests/$file-custom--threshold=$i.txt")
                rate=${rate#*:}
                rates=$(echo "$rates" "$rate")
                
        done
        printf '%10s for %s\n' "$rates" "$file$"
        
done