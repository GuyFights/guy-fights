#pragma once
#include "Core/FixedStep.hpp"
#include <array>
#include <vector>
#include <map>
#include <algorithm>
#include <numeric>
#include <string_view>
namespace gf {
struct Card {int rank{},suit{};};
struct PokerScore {int multiplier{1};const char* name{"High Card"};std::array<double,5> damage{};double total{};};
inline PokerScore scoreHand(const std::array<Card,5>& cards){std::map<int,int> counts;std::vector<int> sorted;for(auto c:cards)++counts[c.rank];for(auto [rank,count]:counts)sorted.push_back(rank);std::vector<int> groups;for(auto [rank,count]:counts)groups.push_back(count);std::sort(groups.rbegin(),groups.rend());const bool flush=std::all_of(cards.begin(),cards.end(),[&](auto c){return c.suit==cards[0].suit;}),straight=sorted.size()==5&&(sorted[4]-sorted[0]==4||sorted==std::vector<int>{2,3,4,5,14});PokerScore s;
 if(flush&&sorted==std::vector<int>{10,11,12,13,14}){s.name="Royal Flush";s.multiplier=100;}else if(flush&&straight){s.name="Straight Flush";s.multiplier=50;}else if(groups[0]==4){s.name="Four of a Kind";s.multiplier=40;}else if(groups[0]==3&&groups[1]==2){s.name="Full House";s.multiplier=20;}else if(flush){s.name="Flush";s.multiplier=15;}else if(straight){s.name="Straight";s.multiplier=10;}else if(groups[0]==3){s.name="Three of a Kind";s.multiplier=10;}else if(groups[0]==2&&groups[1]==2){s.name="Two Pair";s.multiplier=5;}else if(groups[0]==2){s.name="Pair";s.multiplier=2;}
 const std::string_view name=s.name;int highest=0;for(int i=1;i<5;++i)if(cards[i].rank>cards[highest].rank)highest=i;for(int i=0;i<5;++i){const bool selected=name=="High Card"?i==highest:name=="Pair"||name=="Two Pair"?counts[cards[i].rank]==2:name=="Three of a Kind"?counts[cards[i].rank]==3:name=="Four of a Kind"?counts[cards[i].rank]==4:true;if(selected)s.damage[i]=cards[i].rank*s.multiplier;s.total+=s.damage[i];}return s;
}
template<class T>void dealerShuffle(std::vector<T>& v,Random& rng){for(int i=static_cast<int>(v.size())-1;i>0;--i)std::swap(v[i],v[static_cast<int>(rng.unit()*(i+1))]);}
inline std::array<Card,5> randomHand(Random& rng){std::vector<Card> deck;for(int suit=0;suit<4;++suit)for(int rank=1;rank<=14;++rank)deck.push_back({rank,suit});dealerShuffle(deck,rng);std::array<Card,5> hand;std::copy_n(deck.begin(),5,hand.begin());return hand;}
inline std::array<Card,5> strongHand(Random& rng){const double weights[]={.47,.12,.13,.06,.16,.055,.0045,.0005};double roll=rng.unit();int kind=7;for(int i=0;i<8;++i){roll-=weights[i];if(roll<0){kind=i;break;}}std::vector<int> ranks(14),suits{0,1,2,3};std::iota(ranks.begin(),ranks.end(),1);dealerShuffle(ranks,rng);dealerShuffle(suits,rng);auto randomSuit=[&](){return suits[static_cast<int>(rng.unit()*4)];};std::vector<Card> c;
 if(kind==0)c={{ranks[0],suits[0]},{ranks[0],suits[1]},{ranks[1],suits[0]},{ranks[1],suits[1]},{ranks[2],randomSuit()}};
 else if(kind==1||kind==4){for(int i=0;i<3;++i)c.push_back({ranks[0],suits[i]});if(kind==4){c.push_back({ranks[1],suits[0]});c.push_back({ranks[1],suits[1]});}else{c.push_back({ranks[1],randomSuit()});c.push_back({ranks[2],randomSuit()});}}
 else if(kind==5){for(int suit:suits)c.push_back({ranks[0],suit});c.push_back({ranks[1],randomSuit()});}
 else if(kind==3){for(int i=0;i<5;++i)c.push_back({ranks[i],suits[0]});std::array<Card,5> test;std::copy_n(c.begin(),5,test.begin());if(std::string_view(scoreHand(test).name)!="Flush")for(std::size_t i=5;i<ranks.size();++i){test[4]={ranks[i],suits[0]};if(std::string_view(scoreHand(test).name)=="Flush"){c[4]=test[4];break;}}}
 else{std::vector<std::array<int,5>> runs;for(int i=1;i<=10;++i){std::array<int,5> run{i,i+1,i+2,i+3,i+4};if(kind!=6||i!=10)runs.push_back(run);}runs.push_back({14,2,3,4,5});const auto run=kind==7?std::array<int,5>{10,11,12,13,14}:runs[static_cast<int>(rng.unit()*runs.size())];for(int i=0;i<5;++i)c.push_back({run[i],kind==2?(i==0?suits[0]:i==1?suits[1]:randomSuit()):suits[0]});}
 dealerShuffle(c,rng);std::array<Card,5> hand;std::copy_n(c.begin(),5,hand.begin());return hand;
}
inline std::array<Card,5> weightedHand(Random& rng){if(rng.unit()<.175)return strongHand(rng);auto hand=randomHand(rng);if(rng.unit()>=.83)return hand;auto candidate=randomHand(rng);auto a=scoreHand(hand),b=scoreHand(candidate);return b.multiplier>a.multiplier||b.multiplier==a.multiplier&&b.total>a.total?candidate:hand;}
}
