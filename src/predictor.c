//========================================================//
//  predictor.c                                           //
//  Source file for the Branch Predictor                  //
//                                                        //
//  Implement the various branch predictors below as      //
//  described in the README                               //
//========================================================//
#include <stdio.h>
#include "predictor.h"

//
// TODO:Student Information
//
const char *studentName = "Elena and Yuehua";
const char *studentID   = "A16798221 and A18061945";
const char *email       = "etomson@ucsd.edu and yux070@ucsd.edu";

//------------------------------------//
//      Predictor Configuration       //
//------------------------------------//

// Handy Global for use in output routines
const char *bpName[4] = { "Static", "Gshare",
                          "Tournament", "Custom" };

int ghistoryBits; // Number of bits used for Global History
int lhistoryBits; // Number of bits used for Local History
int pcIndexBits;  // Number of bits used for PC index
int bpType;       // Branch Prediction Type
int verbose;

//------------------------------------//
//      Predictor Data Structures     //
//------------------------------------//

//
//TODO: Add your own Branch Predictor data structures here
//

//gshare predictor data structures
uint8_t *gshare_bht; //strictly speaking we only use 2 bits per entry (relevant for calculation)
uint32_t gshare_ghr = 0;
uint32_t gshare_mask = 0;

#define SG 0
#define WG 1
#define WL 2
#define SL 3

//tournament predictor data structures
uint8_t counter;

// the history indexed by the 
// the second thing indexed by the pattern found in the history
uint8_t *local_bht; //local branch history table
uint8_t *local_pht; //local prediction history table
uint8_t gsharePrediction;
uint8_t localPrediction;
uint32_t local_mask = 0;
uint8_t branchDecider = WG; 

//custom predictor data structures
//perceptron predictor: https://www.cs.utexas.edu/~lin/papers/hpca01.pdf
// we need: table of perceptrons (one value per history + a bias term), history register, threshold, training algo
// for an 8KB (64K bits) + 256 bits budget, the paper suggests history length of 34 bits;
// for simplicity i'll just be using a history of 31 bits + 1 bit for bias.
// this suggests 32 values per perceptron => 2048 to split between history and value size
// given 4 bits per value, we can have 512 perceptrons, which is 9 local history bits
// 4 bits per value gives us a range of -7 to 7, cutting out an extra value so we don't have unequal distribution of positive and negative values
// im sorry this is so scuffed :skull:
uint8_t *perceptron_table; // table of perceptrons
uint32_t perceptron_history = 0; // history register
uint32_t perceptron_history_mask = 0; 
uint32_t perceptron_pc_mask = 0; 
int sum = 0;
int perceptron_threshold = 18; // threshold for training (see paper ???) jk 
int size = 12;

//------------------------------------//
//        Predictor Functions         //
//------------------------------------//

// Initialize the predictor
//
void
init_predictor()
{
  //
  //TODO: Initialize Branch Predictor Data Structures
  //
  gshare_bht = (uint8_t *)malloc((1 << ghistoryBits) * sizeof(uint8_t));
  gshare_mask = (1 << ghistoryBits) - 1; // initialize ghistoryBits amount of bits to all 1
  for (int i = 0; i < (1 << ghistoryBits); ++i) {
    gshare_bht[i] = WN; 
  }

//setup the local predictor similarly to the global
  local_bht = (uint8_t *)malloc((1 << lhistoryBits) * sizeof(uint8_t));
  local_pht = (uint8_t *)malloc((1 << pcIndexBits) * sizeof(uint8_t));
  for (int i = 0; i < (1 << lhistoryBits); ++i) {
    local_pht[i] = 0; 
    local_bht[i] = WN;
  }
  local_mask = (1 << lhistoryBits) - 1;


  //setup the perceptron predictor
  perceptron_table = (uint8_t *)malloc((1 << size) * sizeof(uint8_t));
  for(int i = 0; i<(1 << size); ++i){
    perceptron_table[i] = 0x88; //initialize all values to '0''
  }
  perceptron_history_mask = (1 << 31); //instead of masking off bits, we just set the 3st bit to 1 for the bias term
  perceptron_pc_mask = (1 << (size-4)) - 1;
  perceptron_history = 0;

}

// Make a prediction for conditional branch instruction at PC 'pc'
// Returning TAKEN indicates a prediction of taken; returning NOTTAKEN
// indicates a prediction of not taken
//
uint8_t
make_prediction(uint32_t pc)
{
  //
  //TODO: Implement prediction scheme
  //

  // Make a prediction based on the bpType
  switch (bpType) {
    case STATIC:
      return TAKEN;
    case GSHARE:
      {
        uint32_t gshare_index = (gshare_ghr ^ pc) & gshare_mask; 
        return gshare_bht[gshare_index] >= WT ? TAKEN : NOTTAKEN;
      }
    case TOURNAMENT:
      {

        // do global share prediction
        uint32_t gshare_index = gshare_ghr & gshare_mask; 
        gsharePrediction = gshare_bht[gshare_index] >= WT ? TAKEN : NOTTAKEN;

        //do local prediction
          // take pc and mask it and use that to index history, 
          // and use that to index counter table to make prediction 
        uint32_t local_pht_index = pc & ((1 << pcIndexBits) - 1); // mask off pcIndexyBits of pc
        uint32_t local_bht_index = local_pht[local_pht_index];
        localPrediction = local_bht[local_bht_index] >= WT ? TAKEN : NOTTAKEN;

        if(branchDecider <= WG){ // if weak or strong global, do gshare
          return gsharePrediction;
        }
        else{
          return localPrediction;
        }
      }
    case CUSTOM:
      {
        //implementation of perceptron predictor:
        // index into the perceptron table using the PC, and then compute the dot product of the weights and global history
        uint32_t perceptron_index = (pc & perceptron_pc_mask) << 4;
        //each perceptron has 32 values of 4 bits each => each perceptron is 128 bits or 16 bytes.
        // shift to get index of first perceptron weight
        sum = 0;
        for(int i = 0; i < 16; ++i){
          // printf("perceptron_index: %d, perceptron_table[perceptron_index + %d]: %d\n", perceptron_index >> 4, i, perceptron_table[perceptron_index + i]);
          //first four bits
          int8_t weight = perceptron_table[perceptron_index + i] & 0x0F;
          weight -= 8;
          int history_bit = (perceptron_history >> 2*i) & 1;
          sum += (history_bit ? weight : -weight);
          //second four bits
          weight = perceptron_table[perceptron_index + i] >> 4;
          weight -= 8;
          history_bit = (perceptron_history >> (2*i + 1)) & 1;
          sum += (history_bit ? weight : -weight);
        }
        // printf("sum: %d\n", sum);
        gsharePrediction = sum >= 0 ? TAKEN : NOTTAKEN;


        uint32_t local_pht_index = pc & ((1 << pcIndexBits) - 1); // mask off pcIndexyBits of pc
        uint32_t local_bht_index = local_pht[local_pht_index];
        localPrediction = local_bht[local_bht_index] >= WT ? TAKEN : NOTTAKEN;

        if(branchDecider <= WG){ // if weak or strong global, do gshare
          return gsharePrediction;
        }
        else{
          return localPrediction;
        }
      }
    default:
      break;
  }

  // If there is not a compatable bpType then return NOTTAKEN
  return NOTTAKEN;
}

// Train the predictor the last executed branch at PC 'pc' and with
// outcome 'outcome' (true indicates that the branch was taken, false
// indicates that the branch was not taken)
//
void
train_predictor(uint32_t pc, uint8_t outcome)
{
  //
  //TODO: Implement Predictor training
  //
  switch (bpType) {
    case STATIC:
      break;
    case GSHARE:
      {
        uint32_t gshare_index = (gshare_ghr ^ pc) & gshare_mask;
        if (outcome == TAKEN) {
          if (gshare_bht[gshare_index] < ST) {
            gshare_bht[gshare_index]++;
          }
        } else {
          if (gshare_bht[gshare_index] > SN) {
            gshare_bht[gshare_index]--;
          }
        }
        gshare_ghr = ((gshare_ghr << 1) | outcome) & gshare_mask;
      }
      break;
    case TOURNAMENT:
      {
        // train predictor #1: GSHARE
        uint32_t gshare_index = gshare_ghr & gshare_mask;
        if (outcome == TAKEN) {
          if (gshare_bht[gshare_index] < ST) {
            gshare_bht[gshare_index]++;
          }
        } else {
          if (gshare_bht[gshare_index] > SN) {
            gshare_bht[gshare_index]--;
          }
        }
        gshare_ghr = ((gshare_ghr << 1) | outcome) & gshare_mask;


        /*
          #define SN  0			// predict NT, strong not taken
          #define WN  1			// predict NT, weak not taken
          #define WT  2			// predict T, weak taken
          #define ST  3			// predict T, strong taken 

          #define SG 0
          #define WG 1
          #define WL 2
          #define SL 3
        */
        // Train predictor #2: Local
        uint32_t local_pht_index = pc & ((1 << pcIndexBits) - 1); // mask off pcIndexyBits of pc
        uint32_t local_bht_index = local_pht[local_pht_index];
        if (outcome == TAKEN) {
          if (local_bht[local_bht_index] < ST) {
            local_bht[local_bht_index]++;
          }
          } else {
            if (local_bht[local_bht_index] > SN) {
              local_bht[local_bht_index]--;
          }
        }
        local_pht[local_pht_index] = ((local_pht[local_pht_index] << 1) | outcome) & local_mask;

        // decider for which branch decider to use
        if (gsharePrediction != localPrediction){
          if(gsharePrediction == outcome && branchDecider > SG){
            branchDecider --;
          }
          else if(localPrediction == outcome && branchDecider < SL){
            branchDecider ++;
          }
        }
      }
        
    case CUSTOM:
      {
        
        //train the perceptron predictor
        uint32_t perceptron_index = (pc & perceptron_pc_mask) << 4;
        int prediction = sum >= 0 ? TAKEN : NOTTAKEN;
        // printf("prediction: %d, outcome: %d, sum: %d\n", prediction, outcome, sum);
        //the range of our values is strictly 1-15 (subtracting 8 gives -7 to 7)
        if (prediction != outcome || abs(sum) <= perceptron_threshold){
          for(int i = 0; i < 16; ++i){
            //updating in pairs...
            uint8_t *weight_addr = &perceptron_table[perceptron_index + i];
            uint8_t weight = *weight_addr;
            //first half
            int history_bit = (perceptron_history >> 2*i) & 1;
            if (history_bit == outcome && ((*weight_addr) & 0x0F) < 15){
              weight &= 0xF0; 
              weight += ((*weight_addr) & 0x0F) + 1;
              // printf("incrementing first weight\n");
            }
            else if (history_bit != outcome && ((*weight_addr) & 0x0F) > 1){
              weight &= 0xF0; 
              weight += ((*weight_addr) & 0x0F) - 1;
              // printf("decrementing first weight\n");
            }
            //second half
            history_bit = (perceptron_history >> (2*i + 1)) & 1;
            if (history_bit == outcome && ((*weight_addr) >> 4) < 15){
              weight &= 0x0F; 
              weight += (((*weight_addr) >> 4) + 1) << 4;
              // printf("incrementing second weight\n");
            }
            else if (history_bit != outcome && ((*weight_addr) >> 4) > 1){
              weight &= 0x0F; 
              weight += (((*weight_addr) >> 4) - 1) << 4;
              // printf("decrementing second weight\n");
            }
            //update the weight
            // printf("previous weight: %d, new weight:  %d\n", *weight_addr, weight);
            if(abs(weight - *weight_addr) != 0 && abs(weight - *weight_addr) != 1
              && abs(weight - *weight_addr) != 15 && abs(weight - *weight_addr) != 16 && abs(weight - *weight_addr) != 17){
              // printf("previous weight: %d, new weight:  %d\n", *weight_addr, weight);
            }
            *weight_addr = weight;
          }
        }
        
        perceptron_history = ((perceptron_history << 1) | outcome) | perceptron_history_mask;}

                // Train predictor #2: Local
        uint32_t local_pht_index = pc & ((1 << pcIndexBits) - 1); // mask off pcIndexyBits of pc
        uint32_t local_bht_index = local_pht[local_pht_index];
        if (outcome == TAKEN) {
          if (local_bht[local_bht_index] < ST) {
            local_bht[local_bht_index]++;
          }
          } else {
            if (local_bht[local_bht_index] > SN) {
              local_bht[local_bht_index]--;
          }
        }
        local_pht[local_pht_index] = ((local_pht[local_pht_index] << 1) | outcome) & local_mask;

        // decider for which branch decider to use
        if (gsharePrediction != localPrediction){
          if(gsharePrediction == outcome && branchDecider > SG){
            branchDecider --;
          }
          else if(localPrediction == outcome && branchDecider < SL){
            branchDecider ++;
          }
        }
      break;
    default:
      break;
  }
}
