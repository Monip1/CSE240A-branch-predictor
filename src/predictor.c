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
// uint32_t global_hr = 0;
uint32_t local_mask = 0;
// uint32_t global_mask = 0;
uint8_t branchDecider = WG; //TODO not sure what the initial state of which prediction to use should be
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
        uint32_t gshare_index = (gshare_ghr ^ pc) & gshare_mask; 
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
    default:
      break;
  }
}
