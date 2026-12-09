#!/bin/bash

static=--static
gshare=--gshare:13
tournament=--tournament:9:10:10
custom=--custom:73
type=(${static} ${gshare} ${tournament} ${custom})

for trace in ../traces/*; do
   # echo $trace
   rates=""
        for i in {0..13}; do
                #echo ${type[$i]}
                file=${trace##*/}
                # echo $file
                
                rate=$(grep Misprediction "tests/$file-gshare--history=$i.txt")
                rate=${rate#*:}
                rates=$(echo "$rates" "$rate")
                
        done
        printf '%s for %s\n' "$rates" "$file$"
        
done