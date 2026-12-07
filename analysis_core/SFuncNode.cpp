//
//  SFuncNode.cpp
//  mm
//
//  Created by Anna-Monica  on 8/2/18.
//  Copyright © 2018 Anna-Monica. All rights reserved.
//  Copyright © 2020 Gokhan Unel. All rights reserved.
//
#include <cmath>
#include <algorithm>
#include <utility>
#include "SFuncNode.h"
#include "ValueNode.h"
#include "ObjectNode.hpp"

//#define _CLV_
#ifdef _CLV_
#define DEBUG(a) std::cout<<a
#else
#define DEBUG(a)
#endif

void SFuncNode::setTTRaddr( TTreeReader *ttr, string s){
         int maxTTRdist =6;
         m_ttreader=ttr;

         cout << "** sf:"<< s<<"\t"; //this is special function
         special_function=true;
         TTree *at = m_ttreader->GetTree();
         TObjArray *lbranches = at->GetListOfBranches();
         if (lbranches == 0) {
            cerr<<"No branches found in this ntuple!\n";
            exit(-2);
         }
         std::vector<int> distances;
         for (int i = 0; i < lbranches->GetEntries(); ++i) {
          TBranch *abranch = (TBranch*)lbranches->At(i);
          int dist = levenshtein(s, abranch->GetName());
          distances.push_back(dist);
         }

         int minDist = *std::min_element(distances.begin(), distances.end());
         int minIndex = std::distance(distances.begin(), std::min_element(distances.begin(), distances.end()));
         TBranch *ab = (TBranch*)lbranches->At(minIndex);
         std::string bc_name=ab->GetClassName();
         std::string realstr=ab->GetName();
         TLeaf *aleaf = ab->GetLeaf(realstr.c_str());
         std::string type_name = aleaf->GetTypeName();
//         s=realstr; // should I keep the orig?
         cout << " Real Str:"<<realstr<< "\t type:"<<type_name<< " \t dist:"<<minDist << " TTR addr:"<<m_ttreader<<"\n";
         if (minDist > maxTTRdist) {
           cerr <<"ERROR !!!"<< s << " is not a branch in this NTUPLE\n";
           exit(-123);
         }

         if (  type_name.find("loat") != std::string::npos ) {
             ttrdrF = new SFTTreaderF( m_ttreader, realstr);
             ttrdr=ttrdrF;
         } else if (type_name.find("ouble") != std::string::npos ) {
             ttrdrD = new SFTTreaderD( m_ttreader, realstr);
             ttrdr=ttrdrD;
         } else if (type_name.find("UInt") != std::string::npos ) {
             ttrdrUI= new SFTTreaderUI ( m_ttreader, realstr);
             ttrdr=ttrdrUI;
         } else if (type_name.find("nt") != std::string::npos ) {
             ttrdrI= new SFTTreaderI ( m_ttreader, realstr);
             ttrdr=ttrdrI;
         } else if (type_name.find("ool") != std::string::npos ) {
             ttrdrB= new SFTTreaderB ( m_ttreader, realstr);
             ttrdr=ttrdrB;
         } else if (type_name.find("har") != std::string::npos ) {
             ttrdrC= new SFTTreaderC ( m_ttreader, realstr);
             ttrdr=ttrdrC;
	 } else {
             cerr<<"Assuming Float for: "<< s<<"\n";
             ttrdrF = new SFTTreaderF( m_ttreader, realstr);
             ttrdr=ttrdrF;
         }
}

double SFuncNode::evaluate(AnalysisObjects* ao) {

        DEBUG("*******In SF,"<<symbol<<" Extern True/False:"<< ext <<"\n"); 
        if(userObjectA && !ext) {
           DEBUG("\t start user obj A type:"<< ((ObjectNode*)userObjectA)->type<<"\n"); 

           userObjectA->evaluate(ao); // returns 1, hardcoded. see ObjectNode.cpp
           value=((ObjectNode*)userObjectA)->type; //ngu added this as a temporary solution as he uses 2nd creator
           DEBUG("user obj A done.\n"); 
        }
        if(userObjectB && !ext) {
           DEBUG("\t B user obj\n"); 
           userObjectB->evaluate(ao); // returns 1, hardcoded. see ObjectNode.cpp
           DEBUG("user obj B done.\n"); 
        }
        dbxParticle aPart;
        dbxParticle bPart;
        dbxParticle cPart;

        TString unikID="_";

        if ( inputParticlesA.size()>0 ){
           aPart.Reset();
           TLorentzVector ametlv;
           DEBUG("\n input particles A "); 
           for(vector<myParticle*>::iterator i=inputParticlesA.begin();i!=inputParticlesA.end();i++){
               DEBUG("type:"<<(*i)->type<<" index:"<< (*i)->index<< " addr:"<<*i<<  "\t name:"<< (*i)->collection<<"\n");
              int atype=(*i)->type;
                int ai=(*i)->index;
             string ac=(*i)->collection;

             if (atype==7) ac="MET";
               unikID+=ac;             
               unikID+=ai;             

               switch (atype) { 
		  case 10:  aPart.setTlv( aPart.lv()+ao->truth[ac].at(ai).lv()  );   break;
                  case 12:  aPart.setTlv( aPart.lv()+ao->muos[ac].at(ai).lv()   );   break;
                  case  1:  aPart.setTlv( aPart.lv()+ao->eles[ac].at(ai).lv()   );   break;
                  case 11:  aPart.setTlv( aPart.lv()+ao->taus[ac].at(ai).lv()   );   break;
                  case  2:  aPart.setTlv( aPart.lv()+ao->jets[ac].at(ai).lv()   );   break;
                  case 19:  aPart.setTlv( aPart.lv()+ao->track[ac].at(ai).lv() );   break;
                  case 20:  aPart.setTlv( aPart.lv()+ao->combos[ac].at(ai).lv() );   break;
                   case 9:  aPart.setTlv( aPart.lv()+ao->ljets[ac].at(ai).lv()  );   break;
                   case 8:  aPart.setTlv( aPart.lv()+ao->gams[ac].at(ai).lv()   );   break;
                   case 7: DEBUG("MET LV\n ");
                            ametlv.SetPxPyPzE(ao->met[ac].Px(), ao->met[ac].Py(), 0, ao->met[ac].Mod());
                            aPart.setTlv(aPart.lv()+ametlv); // v from MET using same eta approx.
                            break;
                   default: std::cout<<"SFN No such object! ERROR\n";
                            break;

               } // end of switch
           }// end of for

           DEBUG("aPart constructed \t");
        }
        if ( inputParticlesB.size()>0 ){
           bPart.Reset();
           TLorentzVector ametlv;
           DEBUG("\n input particles B "); 
           for(vector<myParticle*>::iterator i=inputParticlesB.begin();i!=inputParticlesB.end();i++){
               DEBUG("type:"<<(*i)->type<<" index:"<< (*i)->index<< " addr:"<<*i<<  "\t name:"<< (*i)->collection<<"\n");
              int atype=(*i)->type;
                int ai=(*i)->index;
             string ac=(*i)->collection;
             if (atype==7) ac="MET";
               unikID+=ac;             
               unikID+=ai;             

               switch (atype) { 
		   case 10:  bPart.setTlv(  bPart.lv()+ao->truth[ac].at(ai).lv() );  break;
                   case 12:  bPart.setTlv(  bPart.lv()+ao->muos[ac].at(ai).lv() );   break;
                   case  1:  bPart.setTlv(  bPart.lv()+ao->eles[ac].at(ai).lv() );   break;
                   case 11:  bPart.setTlv(  bPart.lv()+ao->taus[ac].at(ai).lv() );   break;
                   case  2:  bPart.setTlv(  bPart.lv()+ao->jets[ac].at(ai).lv() );   break;
                   case 20:  bPart.setTlv(  bPart.lv()+ao->combos[ac].at(ai).lv() ); break;
                   case  9:  bPart.setTlv(  bPart.lv()+ao->ljets[ac].at(ai).lv() );  break;
                   case  8:  bPart.setTlv(  bPart.lv()+ao->gams[ac].at(ai).lv() );   break;
                   case  7: DEBUG("MET LV\n ");
                            ametlv.SetPxPyPzE(ao->met[ac].Px(), ao->met[ac].Py(), 0, ao->met[ac].Mod());
                            bPart.setTlv(bPart.lv()+ametlv); // v from MET using same eta approx.
                            break;
                   default: std::cout<<"SFN No such object! ERROR\n";
                            break;

               } // end of switch
           }// end of for

           DEBUG("bPart constructed \t");
        }
        if ( inputParticlesC.size()>0 ){
           cPart.Reset();
           TLorentzVector ametlv;
           DEBUG("\n input particles C "); 
           for(vector<myParticle*>::iterator i=inputParticlesC.begin();i!=inputParticlesC.end();i++){
               DEBUG("type:"<<(*i)->type<<" index:"<< (*i)->index<< " addr:"<<*i<<  "\t name:"<< (*i)->collection<<"\n");
              int atype=(*i)->type;
                int ai=(*i)->index;
             string ac=(*i)->collection;
             if (atype==7) ac="MET";
               unikID+=ac;             
               unikID+=ai;             

             switch (atype) { 
		   case 10:  cPart.setTlv(  cPart.lv()+ao->truth[ac].at(ai).lv() );   break;
                   case 12:  cPart.setTlv(  cPart.lv()+ao->muos[ac].at(ai).lv() );   break;
                   case  1:  cPart.setTlv(  cPart.lv()+ao->eles[ac].at(ai).lv() );   break;
                   case 11:  cPart.setTlv(  cPart.lv()+ao->taus[ac].at(ai).lv() );   break;
                   case  2:  cPart.setTlv(  cPart.lv()+ao->jets[ac].at(ai).lv() );   break;
                   case 20:  cPart.setTlv(  cPart.lv()+ao->combos[ac].at(ai).lv() ); break;
                   case  9:  cPart.setTlv(  cPart.lv()+ao->ljets[ac].at(ai).lv() );  break;
                   case  8:  cPart.setTlv(  cPart.lv()+ao->gams[ac].at(ai).lv() );   break;
                   case  7: DEBUG("MET LV\n ");
                            ametlv.SetPxPyPzE(ao->met[ac].Px(), ao->met[ac].Py(), 0, ao->met[ac].Mod());
                            cPart.setTlv(cPart.lv()+ametlv); // v from MET using same eta approx.
                            break;
                   default: std::cout<<"SFN No such object! ERROR\n";
                            break;

               } // end of switch
           }// end of for

           DEBUG("cPart constructed \t");
        }
        DEBUG ("Before Eval:"<<symbol<<" Value:"<<value<< " Type:"<<type<<"\n");
        if (left != NULL && !userObjectA ) { // there is a child node to evalute, like a weight function. there must be no userObjA.
          value =left->evaluate(ao);
        }

        DEBUG ("Before Symbol:"<<symbol<<" Value:"<<value<< " Type:"<<type<<"\n");
        if(ext) {
             TString extkey =symbol;
                     extkey+="_";
                     extkey+=value;
                     extkey+="_";
                     extkey+=type;
                     extkey+=unikID;

             std::map< std::string, double >::iterator keyit; 

              DEBUG("external user function evaluation. initial Key:"<< extkey<<"\n");
              double retval;
              if (g1 != NULL) {retval=(*g1)(ao, symbol, type, h1 ); // A
                              }
           else if (g2 != NULL) {retval=(*g2)(ao, symbol, type, h2 ); // B
                              }
           else if (g3 != NULL) {retval=(*g3)(ao, symbol, type, h3 ); // C
                              }
           else if (g4 != NULL) {retval=(*g4)(ao, symbol, type, aPart.lv(), h4); // D
                              }
           else if (g5 != NULL) { // E
                if ( BUFFERED_VALUES.find(extkey.Data()) !=BUFFERED_VALUES.end() ){
                   DEBUG("Returning buffered value:"<<(BUFFERED_VALUES[extkey.Data()]) << "\n");
                   return (BUFFERED_VALUES[extkey.Data()]);
                } else { 
                   retval=(*g5)(ao, symbol, type, aPart.lv(), bPart.lv(), cPart.lv(), h5);
                   BUFFERED_VALUES.insert(std::pair<string, double >(extkey.Data(), retval));
                }
              }
           else if (g6 != NULL) { // F
            retval=(*g6)(ao, symbol, type, pv1, pv2, pv3, pv4,  h6);
           }

           return retval;
        }

        if (special_function) {
                  double avalue=ttrdr->readvalue();
                  DEBUG(symbol<<" SF read new attrib:"<< avalue << "\n");
                  return avalue;
        }
        double arv=(*f)(ao, symbol, value);              
        DEBUG("ARV="<<arv<<"\n");
        return arv;
}

void SFuncNode::Reset() {
      DEBUG (" SF Resetting cache \n");
      BUFFERED_VALUES.clear();
    }

double getIndex(AnalysisObjects* ao, string s, float id){ // new internal function
    particleType pid = (particleType)id;
    DEBUG("GETINDEX function\n");
    DEBUG("STR:"<<s<<" Type:"<<pid<<" #Combos types:"<<ao->combos.size() << " #Table types:"<<ao->combosA.size()<<"\n");
    unordered_map <string,  indicesA  >::iterator itp;
    for (itp=ao->combosA.begin();itp!=ao->combosA.end();itp++){
      DEBUG("#Combo typename:"<<itp->first<<"  Table  size:"<<itp->second.tableA.size() <<" maxRow:" 
                              <<itp->second.max_row<< " maxCol:"<< itp->second.max_col <<"\n");
      std::vector< std::vector <int> > mytable= itp->second.tableA;
      for (int anidx=0; anidx < mytable.size(); anidx++) {
         DEBUG(mytable[anidx][0] <<" "<< mytable[anidx][1]); // asume 2 cols
         DEBUG("\n");
         if (pid==muon_t) return mytable[anidx][0];
         if (pid==tau_t ) return mytable[anidx][1];
      }
    }
    return (123); // never here
}

double count(AnalysisObjects* ao, string s, float id) {
    particleType pid = (particleType)id;

    DEBUG("STR:"<<s<<" Type:"<<pid<<" #J types:"<<ao->jets.size() << " #M types:"<<ao->muos.size()<<"\n");
    unordered_map <string, std::vector<dbxJet>  >::iterator it;
    for (it=ao->jets.begin();it!=ao->jets.end();it++){
      DEBUG("\t #Jtypename:"<<it->first<<"    size:"<<it->second.size() <<"\n");
    }

    DEBUG("\n");
    unordered_map <string,  indicesA  >::iterator itp;
    for (itp=ao->combosA.begin();itp!=ao->combosA.end();itp++){
      DEBUG("#ComboA typename:"<<itp->first<<"    size:"<<itp->second.tableA.size() <<"\n");
    }

  //  ValueNode abc=ValueNode();
    switch (pid) {
     case truth_t:    return (ao->truth.at(s).size()); break;
     case track_t:    return (ao->track.at(s).size()); break;
     case muon_t:     return (ao->muos.at(s).size()); break;
     case electron_t: return (ao->eles.at(s).size()); break;
     case tau_t:      return (ao->taus.at(s).size()); break;
     case jet_t:      return (ao->jets.at(s).size()); break;
     case bjet_t:     {ValueNode abc=ValueNode(); return ((abc.tagJets(ao, 1, s) ).size()); break;}
     case lightjet_t: {ValueNode abc=ValueNode(); return ((abc.tagJets(ao, 0, s) ).size()); break;}
     case fjet_t:     return (ao->ljets.at(s).size()); break;
     case photon_t:   return (ao->gams.at(s).size()); break;
     case consti_t:   return (ao->constits.at(s).size()); break;
     case combo_t:    if (ao->combosA.find(s)!=ao->combosA.end() ){
                           DEBUG(s<<" tableA max r,c:"<<ao->combosA.at(s).max_row <<" "<< ao->combosA.at(s).max_col<<"\n");
                           return (ao->combosA.at(s).max_row);
                      } else { 
                           DEBUG(s<<" Normal\n");    // to be continued     
                           return (ao->combos.at(s).size() );
                      }
                      break;
     default:        std::cerr<<"count No such Particle Type:"<<pid<<" for collection:"<<s<<"\n"; return (-1); break;
    }
    return (-1);
}

double met(AnalysisObjects* ao, string s, float id){
     DEBUG("MET:" << ao->met["MET"].Mod() <<"\n");
    return ( ao->met["MET"].Mod() );
}

//MetSig

double resopt(double pt) {return 1.083 - 0.4692*log(pt) + 0.0713*pow(log(pt),2) - 0.00366*pow(log(pt),3);} 

double resophi(double pt) {return pt < 100 ? 1.23*pow(pt, -0.95) : 0.017;} 
// these are only for jets, need to find coefficients for other analysis objects

void rotateXY(TMatrix &mat, TMatrix &mat_new, double phi) {
     double c = cos(phi);
     double s = sin(phi);
     double cc = c*c;
     double ss = s*s;
     double cs = c*s;

     mat_new(0,0) = mat(0,0)*cc + mat(1,1)*ss - cs*(mat(1,0) + mat(0,1));
     mat_new(0,1) = mat(0,1)*cc - mat(1,0)*ss + cs*(mat(0,0) - mat(1,1));
     mat_new(1,0) = mat(1,0)*cc - mat(0,1)*ss + cs*(mat(0,0) - mat(1,1));
     mat_new(1,1) = mat(0,0)*ss + mat(1,1)*cc + cs*(mat(1,0) + mat(0,1));
}

double metsig(AnalysisObjects* ao, string s, float id){  
  double npt, nphi;
  TVector2 softVec = ao->met["MET"];
  TMatrix cov_sum(2,2);
  TMatrix particle_u(2,2),particle_u_rot(2,2);
  for (int nj=0; nj< ao->jets.at("JET").size(); nj++){
    nphi = ao->jets["JET"].at(nj).lv().Phi();
    npt  = ao->jets["JET"].at(nj).lv().Pt();
    double dphi = TVector2::Phi_mpi_pi(ao->met["MET"].Phi() - nphi);
    particle_u(0,0) = pow(resopt(npt)*npt,2);
    particle_u(1,1) = pow(resophi(npt)*npt,2);
    rotateXY(particle_u, particle_u_rot, dphi);
    cov_sum += particle_u_rot;
	  
  }  
  for (int nj=0; nj<ao->muos.at("MUO").size(); nj++){
    nphi = ao->muos["MUO"].at(nj).lv().Phi();
    npt  = ao->muos["MUO"].at(nj).lv().Pt();
    double dphi = TVector2::Phi_mpi_pi(ao->met["MET"].Phi() - nphi);
    particle_u(0,0) = pow(resopt(npt)*npt,2);
    particle_u(1,1) = pow(resophi(npt)*npt,2);
    rotateXY(particle_u, particle_u_rot, dphi);
    cov_sum += particle_u_rot;
  }
  for (int nj=0; nj<ao->eles.at("ELE").size(); nj++){
    nphi = ao->eles["ELE"].at(nj).lv().Phi();
    npt  = ao->eles["ELE"].at(nj).lv().Pt();
    double dphi = TVector2::Phi_mpi_pi(ao->met["MET"].Phi() - nphi);
    particle_u(0,0) = pow(resopt(npt)*npt,2);
    particle_u(1,1) = pow(resophi(npt)*npt,2);
    rotateXY(particle_u, particle_u_rot, dphi);
    cov_sum += particle_u_rot;
  }
  for (int nj=0; nj<ao->gams.at("PHO").size(); nj++){
    nphi = ao->gams["PHO"].at(nj).lv().Phi();
    npt  = ao->gams["PHO"].at(nj).lv().Pt();
    double dphi = TVector2::Phi_mpi_pi(ao->met["MET"].Phi() - nphi);
    particle_u(0,0) = pow(resopt(npt)*npt,2);
    particle_u(1,1) = pow(resophi(npt)*npt,2);
    rotateXY(particle_u, particle_u_rot, dphi);
    cov_sum += particle_u_rot;
  }
  // soft term
  particle_u(0,0) = 10*10;
  particle_u(1,1) = 10*10;
  double dphi2 = TVector2::Phi_mpi_pi(ao->met["MET"].Phi() - softVec.Phi());
  rotateXY(particle_u, particle_u_rot, dphi2);
  cov_sum+=particle_u_rot;

  double varL = cov_sum(0,0);
  double varT = cov_sum(1,1);
  double covLT = cov_sum(0,1);

  double significance = 0;
  double rho = 0;

  double met = ao->met["MET"].Mod();
  if( varL != 0 ){
    rho = covLT / sqrt( varL * varT ) ;
    if (fabs( rho ) >= 0.9 ) rho = 0; //too large - ignore it
    significance = met/sqrt((varL*(1-pow(rho,2))));
  }
  
  return significance;
}

//MetSig end

// HARDMET

double hardmet(AnalysisObjects* ao, string s, float id){
    TLorentzVector hardMET;

    // First, select all jets that pass pt > 30 and |eta| < 5
    std::vector<TLorentzVector> selectedJets;
    for (int nj = 0; nj < ao->jets.at("JET").size(); nj++) {
        TLorentzVector jetLV = ao->jets["JET"].at(nj).lv();
        if (jetLV.Pt() > 30 && fabs(jetLV.Eta()) < 5) {
            selectedJets.push_back(jetLV);
        }
    }

    // Add jets to hardMET only if they are not close to any selected electron or muon (ΔR ≥ 0.4)
    for (const auto& jetLV : selectedJets) {
        bool overlaps = false;

        // Check ΔR with electrons
        for (int ne = 0; ne < ao->eles.at("ELE").size(); ne++) {
            TLorentzVector eleLV = ao->eles["ELE"].at(ne).lv();
            if (eleLV.Pt() > 40 && fabs(eleLV.Eta()) < 2.4 &&
                jetLV.DeltaR(eleLV) < 0.4) {
                overlaps = true;
                break;
            }
        }

        // Check ΔR with muons
        if (!overlaps) {
            for (int nm = 0; nm < ao->muos.at("MUO").size(); nm++) {
                TLorentzVector muoLV = ao->muos["MUO"].at(nm).lv();
                if (muoLV.Pt() > 40 && fabs(muoLV.Eta()) < 2.4 &&
                    jetLV.DeltaR(muoLV) < 0.4) {
                    overlaps = true;
                    break;
                }
            }
        }

        if (!overlaps) {
            hardMET -= jetLV;
        }
    }

    // Add electrons only if they are not close to any selected jet (ΔR ≥ 0.4)
    for (int ne = 0; ne < ao->eles.at("ELE").size(); ne++) {
        TLorentzVector eleLV = ao->eles["ELE"].at(ne).lv();
        if (eleLV.Pt() > 40 && fabs(eleLV.Eta()) < 2.4) {
            bool overlaps = false;
            for (const auto& jetLV : selectedJets) {
                if (jetLV.DeltaR(eleLV) < 0.4) {
                    overlaps = true;
                    break;
                }
            }
            if (!overlaps) {
                hardMET -= eleLV;
            }
        }
    }

    // Add muons only if they are not close to any selected jet (ΔR ≥ 0.4)
    for (int nm = 0; nm < ao->muos.at("MUO").size(); nm++) {
        TLorentzVector muoLV = ao->muos["MUO"].at(nm).lv();
        if (muoLV.Pt() > 40 && fabs(muoLV.Eta()) < 2.4) {
            bool overlaps = false;
            for (const auto& jetLV : selectedJets) {
                if (jetLV.DeltaR(muoLV) < 0.4) {
                    overlaps = true;
                    break;
                }
            }
            if (!overlaps) {
                hardMET -= muoLV;
            }
        }
    }
    double hardMETPT = hardMET.Pt();
    return hardMETPT;
}

double hardmetphi(AnalysisObjects* ao, string s, float id){
    TLorentzVector hardMETphi;

    // First, select all jets that pass pt > 30 and |eta| < 5
    std::vector<TLorentzVector> selectedJets;
    for (int nj = 0; nj < ao->jets.at("JET").size(); nj++) {
        TLorentzVector jetLV = ao->jets["JET"].at(nj).lv();
        if (jetLV.Pt() > 30 && fabs(jetLV.Eta()) < 5) {
            selectedJets.push_back(jetLV);
        }
    }

    // Add jets to hardMETphi only if they are not close to any selected electron or muon (ΔR ≥ 0.4)
    for (const auto& jetLV : selectedJets) {
        bool overlaps = false;

        // Check ΔR with electrons
        for (int ne = 0; ne < ao->eles.at("ELE").size(); ne++) {
            TLorentzVector eleLV = ao->eles["ELE"].at(ne).lv();
            if (eleLV.Pt() > 40 && fabs(eleLV.Eta()) < 2.4 &&
                jetLV.DeltaR(eleLV) < 0.4) {
                overlaps = true;
                break;
            }
        }

        // Check ΔR with muons
        if (!overlaps) {
            for (int nm = 0; nm < ao->muos.at("MUO").size(); nm++) {
                TLorentzVector muoLV = ao->muos["MUO"].at(nm).lv();
                if (muoLV.Pt() > 40 && fabs(muoLV.Eta()) < 2.4 &&
                    jetLV.DeltaR(muoLV) < 0.4) {
                    overlaps = true;
                    break;
                }
            }
        }

        if (!overlaps) {
            hardMETphi -= jetLV;
        }
    }

    // Add electrons only if they are not close to any selected jet (ΔR ≥ 0.4)
    for (int ne = 0; ne < ao->eles.at("ELE").size(); ne++) {
        TLorentzVector eleLV = ao->eles["ELE"].at(ne).lv();
        if (eleLV.Pt() > 40 && fabs(eleLV.Eta()) < 2.4) {
            bool overlaps = false;
            for (const auto& jetLV : selectedJets) {
                if (jetLV.DeltaR(eleLV) < 0.4) {
                    overlaps = true;
                    break;
                }
            }
            if (!overlaps) {
                hardMETphi -= eleLV;
            }
        }
    }

    // Add muons only if they are not close to any selected jet (ΔR ≥ 0.4)
    for (int nm = 0; nm < ao->muos.at("MUO").size(); nm++) {
        TLorentzVector muoLV = ao->muos["MUO"].at(nm).lv();
        if (muoLV.Pt() > 40 && fabs(muoLV.Eta()) < 2.4) {
            bool overlaps = false;
            for (const auto& jetLV : selectedJets) {
                if (jetLV.DeltaR(muoLV) < 0.4) {
                    overlaps = true;
                    break;
                }
            }
            if (!overlaps) {
                hardMETphi -= muoLV;
            }
        }
    }

    double hardMETPHI = hardMETphi.Phi();
    return hardMETPHI;
}

double hardmet2(AnalysisObjects* ao, string s1, float id1, string s2, float id2) {
  TLorentzVector hardMET(0,0,0,0);
  particleType pid1 = (particleType)id1;
  particleType pid2 = (particleType)id2;
  // First vector
    switch (pid1) {
        case truth_t:    for (UInt_t i=0; i<ao->truth.at(s1).size(); i++) hardMET -= ao->truth.at(s1).at(i).lv(); break;
        case muon_t:     for (UInt_t i=0; i<ao->muos.at(s1).size(); i++)  hardMET -= ao->muos.at(s1).at(i).lv();  break;
        case electron_t: for (UInt_t i=0; i<ao->eles.at(s1).size(); i++)  hardMET -= ao->eles.at(s1).at(i).lv();  break;
        case tau_t:      for (UInt_t i=0; i<ao->taus.at(s1).size(); i++)  hardMET -= ao->taus.at(s1).at(i).lv();  break;
        case jet_t:      for (UInt_t i=0; i<ao->jets.at(s1).size(); i++)  hardMET -= ao->jets.at(s1).at(i).lv();  break;
        case fjet_t:     for (UInt_t i=0; i<ao->ljets.at(s1).size(); i++) hardMET -= ao->ljets.at(s1).at(i).lv(); break;
        case photon_t:   for (UInt_t i=0; i<ao->gams.at(s1).size(); i++)  hardMET -= ao->gams.at(s1).at(i).lv();  break;
        case combo_t:    for (UInt_t i=0; i<ao->combos.at(s1).size(); i++) hardMET -= ao->combos.at(s1).at(i).lv(); break;
        default:         std::cerr << "hardmet: No such Particle Type: " << pid1 << "\n"; break;
    }
    // Second vector
    switch (pid2) {
        case truth_t:    for (UInt_t i=0; i<ao->truth.at(s2).size(); i++) hardMET -= ao->truth.at(s2).at(i).lv(); break;
        case muon_t:     for (UInt_t i=0; i<ao->muos.at(s2).size(); i++)  hardMET -= ao->muos.at(s2).at(i).lv();  break;
        case electron_t: for (UInt_t i=0; i<ao->eles.at(s2).size(); i++)  hardMET -= ao->eles.at(s2).at(i).lv();  break;
        case tau_t:      for (UInt_t i=0; i<ao->taus.at(s2).size(); i++)  hardMET -= ao->taus.at(s2).at(i).lv();  break;
        case jet_t:      for (UInt_t i=0; i<ao->jets.at(s2).size(); i++)  hardMET -= ao->jets.at(s2).at(i).lv();  break;
        case fjet_t:     for (UInt_t i=0; i<ao->ljets.at(s2).size(); i++) hardMET -= ao->ljets.at(s2).at(i).lv(); break;
        case photon_t:   for (UInt_t i=0; i<ao->gams.at(s2).size(); i++)  hardMET -= ao->gams.at(s2).at(i).lv();  break;
        case combo_t:    for (UInt_t i=0; i<ao->combos.at(s2).size(); i++) hardMET -= ao->combos.at(s2).at(i).lv(); break;
        default:         std::cerr << "hardmet: No such Particle Type: " << pid2 << "\n"; break;
    }

    return hardMET.Pt();

}

double hlt_iso_mu(AnalysisObjects* ao, string s, float id){
     bool retval=ao->evt.HLT_IsoMu17_eta2p1_LooseIsoPFTau20;
     DEBUG("HLT_ISO_MU:" << retval <<"\n");
    return ( (double)retval );
}
double hlt_trg(AnalysisObjects* ao, string s, float id){
     bool retval=1;
     DEBUG("HLT_TRG "<< s <<":" << retval <<"\n");
     if (ao->evt.hlt_map.find(s)!=ao->evt.hlt_map.end()) retval=ao->evt.hlt_map[s];
     return ( (double)retval );
}


double ht(AnalysisObjects* ao, string s, float id){
    double sum_htjet=0;
    particleType pid = (particleType)id;
    switch (pid){
     case truth_t:    for (UInt_t i=0; i<ao->truth.at(s).size(); i++) sum_htjet+=ao->truth.at(s).at(i).lv().Pt(); break;
     case muon_t:     for (UInt_t i=0; i<ao->muos.at(s).size(); i++) sum_htjet+=ao->muos.at(s).at(i).lv().Pt(); break;
     case electron_t: for (UInt_t i=0; i<ao->eles.at(s).size(); i++) sum_htjet+=ao->eles.at(s).at(i).lv().Pt(); break;
     case tau_t:      for (UInt_t i=0; i<ao->taus.at(s).size(); i++) sum_htjet+=ao->taus.at(s).at(i).lv().Pt(); break;
     case jet_t:      for (UInt_t i=0; i<ao->jets.at(s).size(); i++) sum_htjet+=ao->jets.at(s).at(i).lv().Pt();   break;
     case fjet_t:     for (UInt_t i=0; i<ao->ljets.at(s).size(); i++) sum_htjet+=ao->ljets.at(s).at(i).lv().Pt(); break;
     case photon_t:   for (UInt_t i=0; i<ao->gams.at(s).size(); i++) sum_htjet+=ao->gams.at(s).at(i).lv().Pt(); break;
     case combo_t:    for (UInt_t i=0; i<ao->combos.at(s).size(); i++) sum_htjet+=ao->combos.at(s).at(i).lv().Pt(); break;

     default:        std::cerr<<"ht No such Particle Type:"<<pid <<"\n"; return (-1); break;
    }
    return (sum_htjet);
}

// Which AnalysisObjects collection holds a given object name?
// userfuncA's "id" cannot be trusted for this: fmegajets/sumobj/negsumobj pass a
// particleType there, but fhemisphere packs 100*seed+assoc into the same slot.
static particleType resolveCollectionType(AnalysisObjects* ao, const string& s){
    if (ao->jets.find(s)     != ao->jets.end()     ) return jet_t;
    if (ao->eles.find(s)     != ao->eles.end()     ) return electron_t;
    if (ao->muos.find(s)     != ao->muos.end()     ) return muon_t;
    if (ao->taus.find(s)     != ao->taus.end()     ) return tau_t;
    if (ao->gams.find(s)     != ao->gams.end()     ) return photon_t;
    if (ao->ljets.find(s)    != ao->ljets.end()    ) return fjet_t;
    if (ao->combos.find(s)   != ao->combos.end()   ) return combo_t;
    if (ao->constits.find(s) != ao->constits.end() ) return consti_t;
    if (ao->truth.find(s)    != ao->truth.end()    ) return truth_t;
    if (ao->track.find(s)    != ao->track.end()    ) return track_t;
    return none_t;
}

// gather the four-vectors of one collection, whatever its flavour. Mirrors ht() above.
// The bare .at(s) is safe: resolveCollectionType already confirmed the key is in this map.
static std::vector<TLorentzVector> collectLVs(AnalysisObjects* ao, const string& s, particleType pid){
    std::vector<TLorentzVector> lvs;
    switch (pid){
     case truth_t:    for (UInt_t i=0; i<ao->truth.at(s).size();    i++) lvs.push_back(ao->truth.at(s).at(i).lv());    break;
     case track_t:    for (UInt_t i=0; i<ao->track.at(s).size();    i++) lvs.push_back(ao->track.at(s).at(i).lv());    break;
     case muon_t:     for (UInt_t i=0; i<ao->muos.at(s).size();     i++) lvs.push_back(ao->muos.at(s).at(i).lv());     break;
     case electron_t: for (UInt_t i=0; i<ao->eles.at(s).size();     i++) lvs.push_back(ao->eles.at(s).at(i).lv());     break;
     case tau_t:      for (UInt_t i=0; i<ao->taus.at(s).size();     i++) lvs.push_back(ao->taus.at(s).at(i).lv());     break;
     case jet_t: case bjet_t: case lightjet_t:
                      for (UInt_t i=0; i<ao->jets.at(s).size();     i++) lvs.push_back(ao->jets.at(s).at(i).lv());     break;
     case fjet_t:     for (UInt_t i=0; i<ao->ljets.at(s).size();    i++) lvs.push_back(ao->ljets.at(s).at(i).lv());    break;
     case photon_t:   for (UInt_t i=0; i<ao->gams.at(s).size();     i++) lvs.push_back(ao->gams.at(s).at(i).lv());     break;
     case combo_t:    for (UInt_t i=0; i<ao->combos.at(s).size();   i++) lvs.push_back(ao->combos.at(s).at(i).lv());   break;
     case consti_t:   for (UInt_t i=0; i<ao->constits.at(s).size(); i++) lvs.push_back(ao->constits.at(s).at(i).lv()); break;
     default:  std::cerr<<"collectLVs: no such particle type:"<<pid<<"\n"; break;
    }
    return lvs;
}

// Shrink-and-overwrite ONE collection in place. This is the loop that used to sit inline
// in userfuncA, with ao->jets.at(s) renamed to coll and retjets to in. It has to be a
// template because vector<dbxJet>, vector<dbxMuon> and vector<dbxParticle> are unrelated
// types: the elements share the dbxParticle base, the containers do not.
template <class V> static void writeLVs(V& coll, const std::vector<TLorentzVector>& in){
    for (int ip=(int)coll.size()-1; ip>=0; ip--){
      if (ip > (int)in.size()-1) coll.erase( coll.begin()+ip );
      else                       coll.at(ip).setTlv( in[ip] );
    }
}


// ---------------------------------------------------------------------------
//  Port of the ATLAS EXOT-2021-31 hadronic-boson counters
//    nHiggs(), nZHbb(), nWZhad()
//  from  ttHMultiGFW2-vll4321_VLLmass/cpp/functions.h  (lines 1310, 1401, 1708)
//
//  UNITS: the ATLAS original works in MeV and writes every threshold as X*1.e3.
//         Everything here is in GeV, because CutLang/Delphes jets are in GeV
//         (CLA/delphes.C: alv.SetPtEtaPhiM(...) // all in GeV).
//
//  btag[] is the pseudo-continuous DL1r bin, 1..5:
//         1 = fails 85%, 2 = 85-77%, 3 = 77-70%, 4 = 70-60%, 5 = passes 60%.
//         So "btag >= 2" means tagged at the 85% working point.
//         Confirmed at the ATLAS call site: helpers.py:87,89 pass
//         jets_btagFlag_DL1r_ContinuousBin.
//
//  The ATLAS `nbjet` argument (nJets_OR_DL1r_85) is never read in any of the
//  four functions, so it is not reproduced here.
//
//  Two known ATLAS bugs are reproduced DELIBERATELY -- see the [ATLAS BUG]
//  comments. The goal is to match ATLAS's numbers, not to improve on them:
//  model_0.onnx was trained on the buggy distribution.
// ---------------------------------------------------------------------------

namespace vllboson {

const double kMH   = 125.0;   // GeV
const double kMZ   =  91.12;  // GeV
const double kEtaMax = 2.5;
const int    kNoIdx  = 99;    // ATLAS sentinel; also a legal jet index (see below)

// number of central jets, optionally requiring the 85% b-tag
inline int nCentral(const std::vector<TLorentzVector>& jv,
                    const std::vector<int>& btag, bool requireBTag) {
  int n = 0;
  for (size_t i = 0; i < jv.size(); ++i) {
    if (std::fabs(jv[i].Eta()) >= kEtaMax) continue;
    if (requireBTag && btag[i] < 2) continue;
    ++n;
  }
  return n;
}

inline bool isReserved(const std::vector<int>& mached, int i) {
  return std::find(mached.begin(), mached.end(), i) != mached.end();
}

// ---------------------------------------------------------------------------
// nZHbb(): builds the list of jets reserved by Higgs candidates.
// Entries are (i,99) for a single-jet candidate, (i,j) for a b-b pair.
// functions.h:1401-1570  (the entire Z branch there is commented out)
// ---------------------------------------------------------------------------
inline std::vector<std::pair<int,int> >
zhbb(const std::vector<TLorentzVector>& jv, const std::vector<int>& btag) {

  std::vector<std::pair<int,int> > mached;
  std::vector<double>              mjjh;
  std::vector<std::pair<int,int> > pairsh;

  if (nCentral(jv, btag, true) < 1) return mached;

  // LOOP A: single b-jet with its own mass in the Higgs window
  for (size_t i = 0; i < jv.size(); ++i) {
    if (std::fabs(jv[i].Eta()) >= kEtaMax) continue;
    if (btag[i] < 2) continue;
    if (jv[i].M() > 100.0 && jv[i].M() < 140.0)
      mached.push_back(std::make_pair((int)i, kNoIdx));
  }

  if (nCentral(jv, btag, true) < 2) return mached;

  // LOOP B: all b-b pairs in the 90-140 GeV window.
  // Note LOOP A's jets are NOT excluded here -- verbatim ATLAS behaviour.
  for (size_t i = 0; i + 1 < jv.size(); ++i) {
    if (std::fabs(jv[i].Eta()) >= kEtaMax) continue;
    if (btag[i] < 2) continue;
    for (size_t j = i + 1; j < jv.size(); ++j) {
      if (std::fabs(jv[j].Eta()) >= kEtaMax) continue;
      if (btag[j] < 2) continue;
      double m = (jv[i] + jv[j]).M();
      if (m > 90.0 && m < 140.0) {
        mjjh.push_back(m);
        pairsh.push_back(std::make_pair((int)i, (int)j));
      }
    }
  }

  double res = -1.0, res2 = -1.0;
  int    idx = kNoIdx, idx2 = kNoIdx;

  if (!mjjh.empty()) {
    // LOOP C: global argmin |mH - mjj|. res=-1 makes the first iteration always pass.
    for (size_t i = 0; i < mjjh.size(); ++i)
      if (std::fabs(kMH - res) > std::fabs(kMH - mjjh[i])) { res = mjjh[i]; idx = (int)i; }

    int stjet = pairsh[idx].first;
    int ndjet = pairsh[idx].second;
    mached.push_back(pairsh[idx]);

    // LOOP D: second, jet-disjoint Higgs pair.
    // [ATLAS BUG - functions.h:1487] the test uses `res`, which LOOP C already set
    // to the global minimum over the whole list, instead of `res2`. The strict `>`
    // can therefore never be satisfied, idx2 stays 99, and this pair is never
    // reserved. Reproduced verbatim: it shrinks the veto list that nWZhad sees.
    for (size_t i = 0; i < mjjh.size(); ++i) {
      if ((int)i == idx) continue;
      if (stjet == pairsh[i].first  || stjet == pairsh[i].second ||
          ndjet == pairsh[i].first  || ndjet == pairsh[i].second) continue;
      if (std::fabs(kMH - res) > std::fabs(kMH - mjjh[i])) { res2 = mjjh[i]; idx2 = (int)i; }
    }
    if (idx2 != kNoIdx) mached.push_back(pairsh[idx2]);
  }

  return mached;
}

// ---------------------------------------------------------------------------
// nHiggs()  --  functions.h:1310-1399
// ---------------------------------------------------------------------------
inline int nhiggs(const std::vector<TLorentzVector>& jv, const std::vector<int>& btag) {

  std::vector<double>              mjj;
  std::vector<std::pair<int,int> > pairs;
  int countH = 0;

  if (nCentral(jv, btag, true) < 1) return 0;

  // LOOP A: single b-jet with mass in (100,140) GeV -- unbounded counter
  for (size_t i = 0; i < jv.size(); ++i) {
    if (std::fabs(jv[i].Eta()) >= kEtaMax) continue;
    if (btag[i] < 2) continue;
    if (jv[i].M() > 100.0 && jv[i].M() < 140.0) ++countH;
  }

  if (nCentral(jv, btag, true) < 2) return countH;

  // LOOP B: b-b pairs in (90,140) GeV
  for (size_t i = 0; i + 1 < jv.size(); ++i) {
    if (std::fabs(jv[i].Eta()) >= kEtaMax) continue;
    if (btag[i] < 2) continue;
    for (size_t j = i + 1; j < jv.size(); ++j) {
      if (std::fabs(jv[j].Eta()) >= kEtaMax) continue;
      if (btag[j] < 2) continue;
      double m = (jv[i] + jv[j]).M();
      if (!(m > 90.0 && m < 140.0)) continue;
      mjj.push_back(m);
      pairs.push_back(std::make_pair((int)i, (int)j));
    }
  }

  if (mjj.empty()) return countH;

  double res = -1.0, res2 = -1.0;
  int    idx = kNoIdx, idx2 = kNoIdx;

  // LOOP C: global argmin
  for (size_t i = 0; i < mjj.size(); ++i)
    if (std::fabs(kMH - res) > std::fabs(kMH - mjj[i])) { res = mjj[i]; idx = (int)i; }
  if (idx != kNoIdx) ++countH;

  int stjet = pairs[idx].first;    // unconditional in ATLAS; safe because mjj is non-empty
  int ndjet = pairs[idx].second;

  // LOOP D: [ATLAS BUG - functions.h:1367] same `res`-instead-of-`res2` defect as
  // in zhbb(). idx2 is always 99, so this ++countH is unreachable and nHiggs is
  // capped at (LOOP A count) + 1.
  for (size_t i = 0; i < mjj.size(); ++i) {
    if ((int)i == idx) continue;
    if (stjet == pairs[i].first  || stjet == pairs[i].second ||
        ndjet == pairs[i].first  || ndjet == pairs[i].second) continue;
    if (std::fabs(kMH - res) > std::fabs(kMH - mjj[i])) { res2 = mjj[i]; idx2 = (int)i; }
  }
  if (idx2 != kNoIdx) ++countH;

  return countH;
}

// ---------------------------------------------------------------------------
// nWZhad()  --  functions.h:1708-1843
// NOTE: unlike nhiggs/zhbb this applies NO b-tag requirement -- the W/Z -> qq
// legs are untagged jets (functions.h:1714).
// ---------------------------------------------------------------------------
inline int nwzhad(const std::vector<TLorentzVector>& jv, const std::vector<int>& btag) {

  std::vector<double>              mjj;
  std::vector<std::pair<int,int> > pairs;
  int countH = 0;

  // seed the veto list with everything the Higgs reconstruction claimed
  std::vector<std::pair<int,int> > mached_pairs = zhbb(jv, btag);
  std::vector<int> mached;
  for (size_t i = 0; i < mached_pairs.size(); ++i) {
    mached.push_back(mached_pairs[i].first);
    // ATLAS pushes the literal 99 filler of a single-jet candidate into the veto
    // list, which blacklists jet index 99. Harmless below 100 jets; kept verbatim.
    mached.push_back(mached_pairs[i].second);
  }

  const int ncen = nCentral(jv, btag, false);
  if (ncen < 1) return countH;

  // LOOP A: unreserved single jet with its own mass in (60,110) GeV
  for (size_t i = 0; i < jv.size(); ++i) {
    if (std::fabs(jv[i].Eta()) >= kEtaMax) continue;
    if (isReserved(mached, (int)i)) continue;
    if (jv[i].M() > 60.0 && jv[i].M() < 110.0) {
      ++countH;
      mached.push_back((int)i);
      mached_pairs.push_back(std::make_pair((int)i, kNoIdx));
    }
  }

  if (ncen < 2) return countH;

  // LOOP B: unreserved jet pairs in (60,110) GeV
  for (size_t i = 0; i + 1 < jv.size(); ++i) {
    if (std::fabs(jv[i].Eta()) >= kEtaMax) continue;
    if (isReserved(mached, (int)i)) continue;
    for (size_t j = i + 1; j < jv.size(); ++j) {
      if (std::fabs(jv[j].Eta()) >= kEtaMax) continue;
      if (isReserved(mached, (int)j)) continue;
      double m = (jv[i] + jv[j]).M();
      if (m > 60.0 && m < 110.0) {
        mjj.push_back(m);
        pairs.push_back(std::make_pair((int)i, (int)j));
      }
    }
  }

  if (mjj.empty()) return countH;

  // Four successive greedy picks, each closest to mZ and disjoint from all jets
  // reserved so far. These four DO use res/res2/res3/res4 correctly in ATLAS,
  // so all four are live -- nWZhad's di-jet part is capped at 4.
  double res[4] = { -1.0, -1.0, -1.0, -1.0 };
  int    idx[4] = { kNoIdx, kNoIdx, kNoIdx, kNoIdx };

  for (int k = 0; k < 4; ++k) {
    for (size_t i = 0; i < mjj.size(); ++i) {
      // k==0 needs no exclusion: LOOP B already skipped reserved jets.
      if (k > 0 && (isReserved(mached, pairs[i].first) ||
                    isReserved(mached, pairs[i].second))) continue;
      if (std::fabs(kMZ - res[k]) > std::fabs(kMZ - mjj[i])) { res[k] = mjj[i]; idx[k] = (int)i; }
    }
    if (idx[k] != kNoIdx) {
      ++countH;
      mached.push_back(pairs[idx[k]].first);
      mached.push_back(pairs[idx[k]].second);
      mached_pairs.push_back(pairs[idx[k]]);
    }
  }

  return countH;
}

} // namespace vllboson

// ---------------------------------------------------------------------------
// ADL wrappers for the vllboson:: counters above (see the comments there for
// the ATLAS source lines and the two deliberately-reproduced ATLAS bugs).
//
// The pseudo-continuous DL1r b-tag bin (1..5) is taken from Attribute(0), which
// CLA/delphes.C fills with the raw Jet.BTag. dbxJet::isbtagged_77() cannot be
// used: it is stored as a bool and collapses the bin to 0/1.
// Jets with no attribute fall back to bin 1 (untagged), so a file produced
// without the PseudoContinuousBTagging module yields nHiggs == 0 rather than
// silently treating every jet as b-tagged.
// ---------------------------------------------------------------------------
static bool vll_collect(AnalysisObjects* ao, const string& s, float id,
                        std::vector<TLorentzVector>& jv, std::vector<int>& bt) {
    if ((particleType)id != jet_t) {
        std::cerr << "nHiggsRec/nWZhad: needs a jet collection, got type " << (int)id << "\n";
        return false;
    }
    const std::vector<dbxJet>& js = ao->jets.at(s);
    jv.reserve(js.size()); bt.reserve(js.size());
    for (UInt_t i = 0; i < js.size(); i++) {
        jv.push_back(js.at(i).lv());
        dbxJet& aj = const_cast<dbxJet&>(js.at(i));
        bt.push_back(aj.nAttribute() > 0 ? (int)aj.Attribute(0) : 1);
    }
    return true;
}

double nhiggsrec(AnalysisObjects* ao, string s, float id){
    std::vector<TLorentzVector> jv; std::vector<int> bt;
    if (!vll_collect(ao, s, id, jv, bt)) return -1;
    return (double)vllboson::nhiggs(jv, bt);
}

double nwzhad(AnalysisObjects* ao, string s, float id){
    std::vector<TLorentzVector> jv; std::vector<int> bt;
    if (!vll_collect(ao, s, id, jv, bt)) return -1;
    return (double)vllboson::nwzhad(jv, bt);
}

double userfuncA(AnalysisObjects* ao, string s, int id, std::vector<TLorentzVector> (*func)(std::vector<TLorentzVector> jets, int p1) ){
// string contains what to send
// id is forwarded to func untouched: fmegajets/sumobj/negsumobj ignore it or treat it as a
// particleType, but fhemisphere decodes it as 100*seed+assoc. So the collection flavour is
// resolved from the name instead.

   DEBUG("UserfunctionA, s:"<<s<<" id: "<<id<<"\n");

   particleType pid = resolveCollectionType(ao, s);
   if (pid == none_t) { std::cerr<<"userfuncA: no collection named "<<s<<"\n"; return (0); }

   std::vector<TLorentzVector> myjets = collectLVs(ao, s, pid);

   DEBUG("evaluating external function on collection:"<<s<<" type:"<<pid<<"\n");
   std::vector<TLorentzVector> retjets= (*func)(myjets, id);
   DEBUG("external function Done. size:"<<retjets.size()<<"\n");

   // If func returned more objects than it was given it cannot have done anything useful:
   // fmegajets and fhemisphere both hand back 2 vectors even for a 1-object input, and one
   // of them is null. Leave the collection alone rather than overwrite a real object.
   // sumobj/negsumobj return 1 for any input, so they are unaffected.
   if (retjets.size() > myjets.size()) return (0);

   switch (pid){
     case truth_t:    writeLVs(ao->truth.at(s),    retjets); break;
     case track_t:    writeLVs(ao->track.at(s),    retjets); break;
     case muon_t:     writeLVs(ao->muos.at(s),     retjets); break;
     case electron_t: writeLVs(ao->eles.at(s),     retjets); break;
     case tau_t:      writeLVs(ao->taus.at(s),     retjets); break;
     case jet_t: case bjet_t: case lightjet_t:
                      writeLVs(ao->jets.at(s),     retjets); break;
     case fjet_t:     writeLVs(ao->ljets.at(s),    retjets); break;
     case photon_t:   writeLVs(ao->gams.at(s),     retjets); break;
     case combo_t:    writeLVs(ao->combos.at(s),   retjets); break;
     case consti_t:   writeLVs(ao->constits.at(s), retjets); break;
     default: break;
   }
   return (1);
}

double userfuncB(AnalysisObjects* ao, string s, int id, double (*func)(std::vector<TLorentzVector> jets ) ){
// string contains what to send. Collection flavour is resolved from the name, see userfuncA.

   DEBUG("UserfunctionB :"<<s<<"\n");

   particleType pid = resolveCollectionType(ao, s);
   if (pid == none_t) { std::cerr<<"userfuncB: no collection named "<<s<<"\n"; return (0); }

   std::vector<TLorentzVector> myjets = collectLVs(ao, s, pid);
   if (myjets.size() < 2) return (0);   // fMR indexes j[0] and j[1]
   DEBUG("evaluating external function :"<<s<<"\n");
   double retvalue= (*func)(myjets);
   return (retvalue);
}

double userfuncC(AnalysisObjects* ao, string s, int id, double (*func)(std::vector<TLorentzVector> jets, TVector2 amet ) ){
// string contains what to send. Collection flavour is resolved from the name, see userfuncA.

   DEBUG("UserfunctionC :"<<s<<"\n");

   particleType pid = resolveCollectionType(ao, s);
   if (pid == none_t) { std::cerr<<"userfuncC: no collection named "<<s<<"\n"; return (0); }

        TVector2 mymet=ao->met["MET"];
   std::vector<TLorentzVector> myjets = collectLVs(ao, s, pid);
   if (myjets.size() < 2) return (0);   // fMTR indexes j[0] and j[1]
   DEBUG("evaluating external function :"<<s<<"\n");
   double retvalue= (*func)(myjets, mymet);
   return (retvalue);
}

double userfuncD(AnalysisObjects* ao, string s, int id, TLorentzVector alv, double (*func)(std::vector<TLorentzVector> jets, TLorentzVector amet ) ){
// string contains what to send. Collection flavour is resolved from the name, see userfuncA.

   DEBUG("UserfunctionD :"<<s<<"\n");

   particleType pid = resolveCollectionType(ao, s);
   if (pid == none_t) { std::cerr<<"userfuncD: no collection named "<<s<<"\n"; return (0); }

   std::vector<TLorentzVector> myjets = collectLVs(ao, s, pid);
   if (myjets.size() < 2) return (0);   // fMTR2 indexes j[0] and j[1]
   DEBUG("evaluating external function :"<<s<<"\n");
   double retvalue= (*func)(myjets, alv);
   return (retvalue);
}

double userfuncE(AnalysisObjects* ao, string s, int id, TLorentzVector l1, TLorentzVector l2,  TLorentzVector m1,
         double (*func)(TLorentzVector la, TLorentzVector lb, TLorentzVector amet ) ){
// string contains what to send
// id contains the particle type ASSUME ID=JET TYPE,

   DEBUG("UserfunctionE :"<<s<<"\n");
   DEBUG("evaluating external function :"<<s<<"\n");
   double retvalue= (*func)(l1, l2, m1);
   return (retvalue);
}

double userfuncF(AnalysisObjects* ao, string s, int id, double l1, double l2,  double m1, double l3,
          double (*func)(double la, double lb, double amet, double lab ) ){
// string contains what to send
// id contains the particle type ASSUME ID=JET TYPE,

   DEBUG("UserfunctionF :"<<s<<"\n");
   DEBUG("evaluating external function :"<<s<<"\n");
   double retvalue= (*func)(l1, l2, m1, l3);
   return (retvalue);
}


std::vector<TLorentzVector> negsumobj(std::vector<TLorentzVector> myjets, int p1) {
 TLorentzVector h1;
 for (int i=0; i<myjets.size(); i++) {
  h1+=myjets[i];
 }
 
 std::vector<TLorentzVector> retval;
 retval.push_back(-h1);
 return (retval);
}
std::vector<TLorentzVector> sumobj(std::vector<TLorentzVector> myjets, int p1) {
 TLorentzVector h1;
 for (int i=0; i<myjets.size(); i++) {
  h1+=myjets[i];
 }
 std::vector<TLorentzVector> retval;
 retval.push_back(h1);
 return (retval);
}

std::vector<TLorentzVector> fhemisphere(std::vector<TLorentzVector> myjets, int p1) {
//                                               int p1=100*seed+assoc;
    std::vector<TLorentzVector> myhemispheres;
    int seed=int(p1/100);
    int assoc=int(p1%10);
    // Convert

    std::vector<float> px;
    std::vector<float> py;
    std::vector<float> pz;
    std::vector<float> E;
    for (int i=0; i<myjets.size(); i++) {
      px.push_back(myjets[i].Px());
      py.push_back(myjets[i].Py());
      pz.push_back(myjets[i].Pz());
      E.push_back(myjets[i].E());
    }
    // Run the hemisphere algorithm
    Hemisphere hemis(px, py, pz, E, seed, assoc);
    // Get the vector that gives int values for group number assigned to each jet
    std::vector<int> hemisgroup = hemis.getGrouping();
    // Combine jets in each group into one object
    TLorentzVector h1, h2;
    for (int i=0; i<myjets.size(); i++) {
      int hg = hemisgroup[i];
      if (hg == 1) h1 += myjets[i];
      if (hg == 2) h2 += myjets[i];
    }
    myhemispheres.push_back(h1);
    myhemispheres.push_back(h2);
    return myhemispheres;

}

double fMT2(TLorentzVector lep1, TLorentzVector lep2, TLorentzVector amet){
  double retval;
  DEBUG("MT2 function wrapper\n");
  mt2_bisect::mt2 mt2_event;
// Set momenta and the mass of the invisible particle, mn:
// where array pa[0..2], pb[0..2], pmiss[0..2] contains (mass,px,py)
  double pa[3], pb[3], pmiss[3];
  pa[0]=lep1.M();  pb[0]=lep2.M();  pmiss[0]=amet.M();
  pa[1]=lep1.Px(); pb[1]=lep2.Px(); pmiss[1]=amet.Px();
  pa[2]=lep1.Py(); pb[2]=lep2.Py(); pmiss[2]=amet.Py();
  double mn=0.0;

  mt2_event.set_momenta( pa, pb, pmiss );
  mt2_event.set_mn( mn );
  retval=mt2_event.get_mt2();
  return (retval);
}

double none(AnalysisObjects* ao, string s, float id){
    return 0;
}
double all(AnalysisObjects* ao, string s, float id){
    return 1;
}

double uweight(AnalysisObjects* ao, string s, float value){
        ao->evt.user_evt_weight *= value;
        return 1;
}

double lepsf(AnalysisObjects* ao, string s, float value){
        ao->evt.user_evt_weight *= ao->evt.weight_leptonSF;
        return 1;
}

double btagsf(AnalysisObjects* ao, string s, float value){
        ao->evt.user_evt_weight *= ao->evt.weight_bTagSF_77;
        return 1;
}

double xslumicorrsf(AnalysisObjects* ao, string s, float value){
	ao->evt.user_evt_weight *= ao->evt.correction_weight;
	ao->evt.user_evt_weight *= ao->evt.luminosity_weight;
	ao->evt.user_evt_weight *= ao->evt.weight_xsec;
	return 1;
}
double specialsf(AnalysisObjects* ao, string s, float value){
        return 1;
}

int levenshtein(const std::string &s1_input, const std::string &s2_input) {

    std::string s1 = s1_input, s2 = s2_input;
    std::transform(s1.begin(), s1.end(), s1.begin(), [](unsigned char c){ return std::tolower(c); });
    std::transform(s2.begin(), s2.end(), s2.begin(), [](unsigned char c){ return std::tolower(c); });

    if (s1[0] != s2[0]) return 1000;

    const size_t len1 = s1.size(), len2 = s2.size();
    std::vector<std::vector<int>> d(len1 + 1, std::vector<int>(len2 + 1));

    d[0][0] = 0;
    for(unsigned int i = 1; i <= len1; ++i) d[i][0] = i;
    for(unsigned int i = 1; i <= len2; ++i) d[0][i] = i;

    for(unsigned int i = 1; i <= len1; ++i)
        for(unsigned int j = 1; j <= len2; ++j)
            d[i][j] = std::min({ d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (s1[i - 1] == s2[j - 1] ? 0 : 1) });

    return d[len1][len2];
};

TMatrixDSym TLVecToTensor(TLorentzVector obj){
  TMatrixDSym retTensor(3); 
  retTensor.Zero();
  retTensor[0][0] += obj.Px() * obj.Px();
  retTensor[1][1] += obj.Py() * obj.Py();
  retTensor[2][2] += obj.Pz() * obj.Pz();
  retTensor[0][1] += obj.Px() * obj.Py();
  retTensor[1][0] += obj.Py() * obj.Px();
  retTensor[0][2] += obj.Px() * obj.Pz();
  retTensor[2][0] += obj.Pz() * obj.Px();
  retTensor[1][2] += obj.Py() * obj.Pz();
  retTensor[2][1] += obj.Pz() * obj.Py();
  return retTensor;
}

TMatrixDSym getMomentumTensor(AnalysisObjects* ao, string s, float id){
  TMatrixDSym retTensor(3);
  particleType pid = (particleType)id;
  retTensor.Zero();
  switch (pid){
  case truth_t:    for (UInt_t i=0; i<ao->truth.at(s).size(); i++) retTensor+=TLVecToTensor(ao->truth.at(s).at(i).lv()); break;
  case muon_t:     for (UInt_t i=0; i<ao->muos.at(s).size(); i++) retTensor+=TLVecToTensor(ao->muos.at(s).at(i).lv()); break;
  case electron_t: for (UInt_t i=0; i<ao->eles.at(s).size(); i++) retTensor+=TLVecToTensor(ao->eles.at(s).at(i).lv()); break;
  case tau_t:      for (UInt_t i=0; i<ao->taus.at(s).size(); i++) retTensor+=TLVecToTensor(ao->taus.at(s).at(i).lv()); break;
  case jet_t:      for (UInt_t i=0; i<ao->jets.at(s).size(); i++) retTensor+=TLVecToTensor(ao->jets.at(s).at(i).lv());   break;
  case fjet_t:     for (UInt_t i=0; i<ao->ljets.at(s).size(); i++) retTensor+=TLVecToTensor(ao->ljets.at(s).at(i).lv()); break;
  case photon_t:   for (UInt_t i=0; i<ao->gams.at(s).size(); i++) retTensor+=TLVecToTensor(ao->gams.at(s).at(i).lv()); break;
  case combo_t:    for (UInt_t i=0; i<ao->combos.at(s).size(); i++) retTensor+=TLVecToTensor(ao->combos.at(s).at(i).lv()); break;
  default:         std::cerr<<"momentum tensor: No such Particle Type:"<<pid<<" for collection:"<<s<<"\n"; break;
  }
  retTensor *= 1./(retTensor[0][0]+retTensor[1][1]+retTensor[2][2]);
  return retTensor;
}

double fAplanarity(AnalysisObjects* ao, string s, float id){
  double retval;
  int ao_size = count(ao,s,id);
  if( ao_size > 2 ){
    TMatrixDSym momentumTensor(3);
    TVectorD eigenValues(3);
    momentumTensor = getMomentumTensor(ao,s,id);
    TMatrixDSymEigen eigenSystem(momentumTensor);
    eigenValues = eigenSystem.GetEigenValues();
    retval = 1.5 * eigenValues(2);
    return retval;
  } 
  else { 
    retval = 0.;
  }
  return retval;
}

double fSphericity(AnalysisObjects* ao, string s, float id){
  double retval;
  int ao_size = count(ao,s,id);
  if( ao_size > 2 ){
    TMatrixDSym momentumTensor(3);
    TVectorD eigenValues(3);
    momentumTensor = getMomentumTensor(ao,s,id);
    TMatrixDSymEigen eigenSystem(momentumTensor);
    eigenValues = eigenSystem.GetEigenValues();
    retval = 1.5 * (eigenValues(1)+eigenValues(2));
    return retval;
  } 
  else { 
    retval = 0.;
  }
  return retval;
}
