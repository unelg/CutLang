#include "FuncNode.h"

//#define _CLV_
#ifdef _CLV_
#define DEBUG(a) std::cout<<a
#else
#define DEBUG(a)
#endif

void FuncNode::ResetParticles(){
      for(int i=0;i<originalParticles.size();i++){
/*
        cout <<"O Collection:"<<originalParticles[i].collection<<" type:"<< originalParticles[i].type<<" index:"<<originalParticles[i].index<<"\n";
        cout <<"R Collection:"<<inputParticles[i]->collection<<" type:"<< inputParticles[i]->type<<" index:"<<inputParticles[i]->index<<"\n";
*/
        DEBUG("Recall orig i:"<<originalParticles[i].index);
        *(inputParticles[i])=originalParticles[i];
      }
}
 
   
// number of members in collection coll of |type| atype for this event, -1 for an unknown type.
// .at() throws if the collection was never built; callers catch it.
static int collectionSize(AnalysisObjects *ao, int atype, const string& coll){
        switch (atype){
           case 12: return (ao->muos).at(coll).size();
           case 10: return (ao->truth).at(coll).size();
            case 1: return (ao->eles).at(coll).size();
            case 2: return (ao->jets).at(coll).size();
            case 7: return 1;
            case 8: return (ao->gams).at(coll).size();
            case 9: return (ao->ljets).at(coll).size();
           case 11: return (ao->taus).at(coll).size();
           case 19: return (ao->track).at(coll).size();
           case 20: return (ao->combos)[coll].size();
           case 21: return (ao->jets).at(coll).size();
          default: return -1;
        }
}

int FuncNode::partConstruct(AnalysisObjects *ao, std::vector<myParticle*> *input, dbxParticle* inputPart){
        inputPart->Reset();
// ADD(a, b, ...): each whole-collection entry stands for all its members in this event.
        std::vector<myParticle>  vsumParts;
        std::vector<myParticle*> vsumList;
        bool hasVsum=false;
        for (unsigned int ip=0; ip<input->size(); ip++) if (input->at(ip)->index==VSUM_ALL_IDX) { hasVsum=true; break; }
        if (hasVsum) {
         for (unsigned int ip=0; ip<input->size(); ip++){
           myParticle q=*(input->at(ip));
           if (q.index!=VSUM_ALL_IDX) { vsumParts.push_back(q); continue; }
           int n;
           try { n=collectionSize(ao, abs(q.type), q.collection); } catch(...) { return -1; }
           if (n<0) { cerr << "ADD: unsupported particle type:"<<q.type<<" collection:"<<q.collection<<"\n"; return -1; }
           for (int k=0; k<n; k++) { q.index=k; vsumParts.push_back(q); }
         }
         for (unsigned int ip=0; ip<vsumParts.size(); ip++) vsumList.push_back(&vsumParts[ip]);
         input=&vsumList;
        }
        DEBUG("\n");
        for(vector<myParticle*>::iterator i=input->begin();i!=input->end();i++){
         DEBUG("CONSTRUCT type:"<<(*i)->type<<" index:"<< (*i)->index<< " addr:"<<*i<<  "\t name:"<< (*i)->collection<<"\n");
         if (((*i)->collection).size() < 1 && abs((*i)->type)!=7 ) cerr << "Object name SHOULD NOT be empty. type:"<<(*i)->type
                            << " size:"<< ((*i)->collection).size()<< " idx:"<<(*i)->index <<"\n"; 
        }
        int ka;
        DEBUG("inputPart q:"<<inputPart->q()<<" pdgID:"<<inputPart->pdgID()<<"\n");
        for(vector<myParticle*>::iterator i=input->begin();i!=input->end();i++){
                int atype=abs((*i)->type);
          short int sgn=atype/(*i)->type;
                int ai=(*i)->index;
             string ac=(*i)->collection;
             if (ai >= 10000) continue; // skip the loop particles
             if (atype==7) ac="MET";
                DEBUG("adding:"<<ac<<" idx:"<<ai<<" type:"<<atype<<"\n");
                switch (atype) {  //----burada STR ile mapda find ediliyor
		                           case track_t: {
                                                         DEBUG("track:"<< (*i)->index <<" ");
                                                         auto *trackvec = (ao->track.count(ac)) ? &ao->track[ac] : nullptr;
                                                         if (!trackvec || ai>=trackvec->size()) return -1;
                                                         auto &antrack = trackvec->at(ai);
		                                         inputPart->setTlv(  inputPart->lv()+sgn*antrack.lv()); 
		                                         inputPart->setCharge(inputPart->q()+antrack.q()  );
		                                         inputPart->setPdgID(antrack.pdgID()  );
		                                         inputPart->setPtCone(antrack.PtCone()  );
		                                         inputPart->setParticleIndx(inputPart->ParticleIndx() + antrack.ParticleIndx()  );
                                                         ka=antrack.nAttribute();
                                                         DEBUG("Trk Nattr:"<<ka<<"\n");
                                                         for (int anat=0; anat<ka; anat++) {
                                                         //cout << "TRKAttr:"<<anat<< " :"<<antrack.Attribute(anat)<<"\n";
                                                            inputPart->addAttribute(antrack.Attribute(anat) );
                                                         }
//                                                          cout <<"----------------done----------------------\n";
		                                         break;
                                                         }
		                           case truth_t: {
                                                         DEBUG("truth:"<< (*i)->index <<" ");
                                                         auto *truthvec = (ao->truth.count(ac)) ? &ao->truth[ac] : nullptr;
                                                         if (!truthvec || ai>=truthvec->size()) return -1; 
                                                         auto &antruth = truthvec->at(ai);
		                                         inputPart->setTlv(  inputPart->lv()+sgn*antruth.lv()); 
		                                         inputPart->setCharge(inputPart->q()+antruth.q()  );
		                                         inputPart->setPdgID(inputPart->pdgID() + antruth.pdgID()  );
		                                         inputPart->setParticleIndx(antruth.ParticleIndx()  );
                                                         ka=antruth.nAttribute();
                                                         DEBUG("Gen Nattr:"<<ka<<"\n");
                                                         for (int anat=0; anat<ka; anat++) {
                   //                                         cout << "GenAttr:"<<anat<< " :"<<antruth.Attribute(anat)<<"\n";
                                                            inputPart->addAttribute(antruth.Attribute(anat) );
                                                         }
                                                        if (special_function) {
                                             			int nix=antruth.ParticleIndx();
								double avalue=ttrdr->readvalue(nix, m_ttreader);
                                          			DEBUG(ac<<"read and pushed new attrib:"<< avalue << "\n");
      								inputPart->addAttribute(avalue);
                                                        }
		                                        break;
                                                         }
                                           case muon_t: { //ao->muons_map-->find...
                                                        auto *muvec = (ao->muos.count(ac)) ? &ao->muos[ac] : nullptr;
                                                        if (!muvec || ai>=muvec->size()) return -1; 
                                                        auto &anmu = muvec->at(ai);
                                                        inputPart->setTlv(  inputPart->lv()+sgn*anmu.lv() ); 
                                                        inputPart->setCharge(inputPart->q()+anmu.q()  );
  							inputPart->setPdgID(inputPart->pdgID() + anmu.pdgID()  );
//							inputPart->setPdgID(anmu.pdgID()  );
							inputPart->setParticleIndx(inputPart->ParticleIndx() + anmu.ParticleIndx()  );
                                                        inputPart->setIsTight (anmu.isTight() ); 
                                                        inputPart->setIsMedium(anmu.isMedium() ); 
                                                        inputPart->setIsLoose (anmu.isLoose() ); 
                                                        ka=anmu.nAttribute();
                                                        for (int anat=0; anat<ka; anat++) inputPart->addAttribute(anmu.Attribute(anat) );
//                                                        inputPart->addAttribute(anmu.isZCand() );
                                                        if (special_function) {
                                             			int nix=anmu.ParticleIndx();
                                                                //cout<<"Will read nix:"<<nix<<" addr:"<<m_ttreader<<"\n";
                                                                DEBUG("Will read nix:"<<nix<<"\n");
								double avalue=ttrdr->readvalue(nix, m_ttreader);
                                                                //cout<<"Val:"<<avalue<<"\n";
                                          			DEBUG(ac<<"read and pushed new attrib:"<< avalue << "\n");
      								inputPart->addAttribute(avalue);
                                                        }
                                                        DEBUG("muon:"<<(*i)->index <<"  q:"<<anmu.q()<<"  Pt:" <<anmu.lv().Pt()<<"  ");
                                                        break;
                                                         }
                                       case electron_t: {
                                                        auto *elvec = (ao->eles.count(ac)) ? &ao->eles[ac] : nullptr;
							if (ai>=ao->eles[ac].size()) return -1;
                                                        auto &anele = elvec->at(ai);
                                                        inputPart->setTlv(inputPart->lv() + sgn*anele.lv());
					//		inputPart->setTlv(inputPart->lv() + sgn*ao->eles[ac].at(ai).lv() ); 

                                                        inputPart->setCharge(inputPart->q()+anele.q()  );
							inputPart->setPdgID(inputPart->pdgID() + anele.pdgID()  );
							inputPart->setParticleIndx(anele.ParticleIndx()  );
                                                        inputPart->setIsTight (anele.isTight() ); 
                                                        inputPart->setIsMedium(anele.isMedium() ); 
                                                        inputPart->setIsLoose (anele.isLoose() ); 
                                                        ka=anele.nAttribute();
                                                        DEBUG("e- Nattr:"<<ka<<"\n");
                                                        for (int anat=0; anat<ka; anat++) inputPart->addAttribute(anele.Attribute(anat) );
                                                        inputPart->addAttribute(anele.isZCand() );
                                                        if (special_function) {
                                             			int nix=anele.ParticleIndx();
								double avalue=ttrdr->readvalue(nix, m_ttreader);
                                          			DEBUG(ac<<"read and pushed new attrib:"<< avalue << "\n");
      								inputPart->addAttribute(avalue);
                                                        }
                                                        DEBUG("electron:"<<(*i)->index<<"  ");
                                                        break;
                                                        }
                                            case tau_t: {
                                                        auto *tauvec = (ao->taus.count(ac)) ? &ao->taus[ac] : nullptr;
							if (!tauvec || ai>=tauvec->size()) return -1;
                                                        auto &antau = tauvec->at(ai);
							inputPart->setTlv(  inputPart->lv()+sgn*antau.lv() ); 
                                                        inputPart->setCharge(inputPart->q()+antau.q()  );
							inputPart->setPdgID(inputPart->pdgID() + antau.pdgID()  );
							inputPart->setParticleIndx(antau.ParticleIndx()  );
                                                        inputPart->setIsTight (antau.isTight() ); 
                                                        inputPart->setIsMedium(antau.isMedium() ); 
                                                        inputPart->setIsLoose (antau.isLoose() ); 
                                                        ka=antau.nAttribute();
                                                        for (int anat=0; anat<ka; anat++) inputPart->addAttribute(antau.Attribute(anat) );
                                                        if (special_function) {
                                             			int nix=antau.ParticleIndx();
								double avalue=ttrdr->readvalue(nix, m_ttreader);
                                          			DEBUG(ac<<"read and pushed new attrib:"<< avalue << "\n");
      								inputPart->addAttribute(avalue);
                                                        }
                                                        DEBUG("TAU:"<<ai<<"  ");
                                                        break;
                                                        }
                                      case muonlikeV_t: v_eta=ao->muos[ac].at(ai).lv().Eta();
                                                        ametlv.SetPtEtaPhiM(ao->met[ac].Mod(), v_eta,ao->met[ac].Phi(),0);
                                                        inputPart->setTlv(inputPart->lv()+sgn*ametlv); // met4v is v from MET using same eta approx.
                                                        DEBUG("muMET ");
                                                        break;
                                  case electronlikeV_t: v_eta=ao->eles[ac].at(ai).lv().Eta();
                                                        ametlv.SetPtEtaPhiM(ao->met[ac].Mod(), v_eta,ao->met[ac].Phi(),0);
                                                        inputPart->setTlv(inputPart->lv()+sgn*ametlv); // v from MET using same eta approx.
                                                        DEBUG("eleMET ");
                                                        break;
                                          case pureV_t: DEBUG("MET LV\n ");
                                                        ametlv.SetPxPyPzE(ao->met[ac].Px(), ao->met[ac].Py(), 0, ao->met[ac].Mod());
                                                        inputPart->setTlv(inputPart->lv()+sgn*ametlv); 
                                                        break;
                                         case photon_t: {
                                                        DEBUG("gamma:"<< (*i)->index <<" ");
                                                        auto *gamvec = (ao->gams.count(ac)) ? &ao->gams[ac] : nullptr;
                                                        if (!gamvec || ai>=gamvec->size()) return -1; 
                                                        auto &angam = gamvec->at(ai);
                                                        inputPart->setTlv(inputPart->lv()+sgn*angam.lv()); 
							inputPart->setParticleIndx(angam.ParticleIndx()  );
                                                        ka=angam.nAttribute();
                                                        inputPart->setIsTight (angam.isTight() ); 
                                                        inputPart->setIsMedium(angam.isMedium() ); 
                                                        inputPart->setIsLoose (angam.isLoose() ); 
                                                        for (int anat=0; anat<ka; anat++) inputPart->addAttribute(angam.Attribute(anat) );
                                                        if (special_function) {
                                             			int nix=angam.ParticleIndx();
								double avalue=ttrdr->readvalue(nix, m_ttreader);
                                          			DEBUG(ac<<"read and pushed new attrib:"<< avalue << "\n");
      								inputPart->addAttribute(avalue);
                                                        }
                                                        break;
                                                         }
                                            case jet_t: {
                                                        DEBUG("jet:"<<ai<<" \t");
                                                        auto *jetvec = (ao->jets.count(ac)) ? &ao->jets[ac] : nullptr;
                                                        if (!jetvec || ai>=jetvec->size()) return -1; 
                                                        auto &anjet = jetvec->at(ai);
                                                        inputPart->setTlv(inputPart->lv()+sgn*anjet.lv() ); // any jet
                                                        inputPart->setFlavor(inputPart->Flavor() +anjet.Flavor()   );
                                                        inputPart->setCharge(inputPart->q()+anjet.q()  );
                                                        inputPart->setIsTight (anjet.isTight() // previous value 
                                                                     | (anjet.isbtagged_77() + 2*anjet.isTautagged() // bitwise or
                                                            ) ); 
                                                        inputPart->setIsMedium(anjet.isMedium() ); 
                                                        inputPart->setIsLoose (anjet.isLoose() ); 
							inputPart->setParticleIndx(anjet.ParticleIndx()  );
                                                        ka=anjet.nAttribute();
                                                        for (int anat=0; anat<ka; anat++) inputPart->addAttribute(anjet.Attribute(anat) );
                                                        if (special_function) {
                                             			int nix=anjet.ParticleIndx();
								double avalue=ttrdr->readvalue(nix, m_ttreader);
                                          			DEBUG(ac<<"read and pushed new attrib:"<< avalue << "\n");
      								inputPart->addAttribute(avalue);
                                                        }
                                                        break;
                                                        }

                                           case fjet_t: {
                                                        DEBUG("FatJet:"<< ai<<" \n");
                                                        auto *ljetvec = (ao->ljets.count(ac)) ? &ao->ljets[ac] : nullptr;
                                                        if (!ljetvec || ai>=ljetvec->size()) return -1;
                                                        auto &anljet = ljetvec->at(ai);
                                                        inputPart->setTlv(inputPart->lv()+sgn*anljet.lv());
                                                        inputPart->setFlavor(inputPart->Flavor() +anljet.Flavor()   );
							inputPart->setParticleIndx(anljet.ParticleIndx()  );
                                                        inputPart->setIsTight( inputPart->isTight() // add to the existing one
                                                                 + anljet.isbtagged_77() +100* anljet.isTautagged() );
                                                        ka=anljet.nAttribute();
                                                        for (int anat=0; anat<ka; anat++) inputPart->addAttribute(anljet.Attribute(anat) );
                                                        break; 
                                                        }
                                         
					   case bjet_t: inputPart->setTlv(inputPart->lv()+sgn*tagJets(ao, 1, ac)[ ai ].lv() ); // b jet
                                                        inputPart->setIsTight( tagJets(ao,1, ac)[ai].isbtagged_77()   );
                                                        if (special_function) {
                                             			int nix=ao->ljets[ac].at(ai).ParticleIndx();
								double avalue=ttrdr->readvalue(nix, m_ttreader);
                                          			DEBUG(ac<<"read and pushed new attrib:"<< avalue << "\n");
      								inputPart->addAttribute(avalue);
                                                        }
                                                        DEBUG("b-jet:"<<ai<<"  ");
                                                        break;
                                       case lightjet_t: inputPart->setTlv(inputPart->lv()+sgn*tagJets(ao, 0, ac)[ ai ].lv()); 
                                                        inputPart->setIsTight( tagJets(ao,0, ac)[ai].isbtagged_77()   );
//							inputPart->setParticleIndx(inputPart->ParticleIndx() + ao->ljets[ac].at(ai).ParticleIndx()  );
                                                        DEBUG("qgjet:"<<ai<<" ");
                                                        break;
                                          case combo_t: {
                                                        DEBUG("combo:"<< (*i)->index <<" ");
                                                        auto *combovec = (ao->combos.count(ac)) ? &ao->combos[ac] : nullptr;
                                                        if (!combovec || ai>=combovec->size()) return -1;
                                                        auto &ancombo = combovec->at(ai);
                                                        inputPart->setTlv(  inputPart->lv()+sgn*ancombo.lv());
                                                        inputPart->setCharge(inputPart->q()+ancombo.q()  );
                                                        DEBUG("initial pdgID:"<< inputPart->pdgID() <<" add pdgID:"<<ancombo.pdgID()<<"\n");
							inputPart->setPdgID(inputPart->pdgID()+ancombo.pdgID()  );
                                                        inputPart->setIsTight(inputPart->isTight() | ancombo.isTight() );
                                                        break;
                                                        }

                                         case consti_t: {
                                                        DEBUG("consti:"<<(*i)->index <<" ");
                                                        auto *constivec = (ao->constits.count(ac)) ? &ao->constits[ac] : nullptr;
                                                        if (!constivec || ai>=constivec->size()) return -1;
                                                        auto &anconsti = constivec->at(ai);
                                                        inputPart->setTlv(  inputPart->lv()+sgn*anconsti.lv()); 
                                                        inputPart->setCharge(inputPart->q()+anconsti.q()  );
                                                        DEBUG("initial pdgID:"<< inputPart->pdgID() <<" add pdgID:"<<anconsti.pdgID()<<"\n");
							inputPart->setPdgID(inputPart->pdgID()+anconsti.pdgID()  );
                                                        break;
                                                        }

                                            default: std::cout<<"FN. No such object of type "<<atype<<" collection:"<<ac<<" idx:"<<ai<<" ERROR!\n";
                                                        exit(1);
                                                        break;
                                } // end of case
        }// end of for
	
return 0;
}

void FuncNode::setParticleIndex(int order, int newIndex){
                inputParticles.at(order)->index=newIndex;
}
void FuncNode::setParticleType(int order, int newType){
                inputParticles.at(order)->type=newType;
}
void FuncNode::setParticleCollection(int order, string newName){
                inputParticles.at(order)->collection=newName;
}

void FuncNode::setUserObjects(Node *objectNodea, Node *objectNodeb, Node *objectNodec, Node *objectNoded){
        userObjectA=objectNodea;
        userObjectB=objectNodeb;
        userObjectC=objectNodec;
        userObjectD=objectNoded;
}

void FuncNode::setTTRaddr( TTreeReader *ttr, string s) {
         int maxTTRdist = 6;
         m_ttreader=ttr;

         DEBUG("TTR SF:"<< s<< " addr:"<<ttr<<"\t"); //this is special function
         special_function=true;
         TTree *at = m_ttreader->GetTree();
         TObjArray *lbranches = at->GetListOfBranches();
         if (lbranches == 0) {
            cerr<<"No branches found in this ntuple!\n";
            exit(-2);
         }
         // Search LEAVES rather than top-level branches: split collections
         // (e.g. Delphes TClonesArray "Jet") expose "Jet.BTag" only as a sub-branch,
         // which GetListOfBranches() never returns. Leaves carry both the full name
         // and the type, and avoid the NULL GetLeaf() dereference below.
         TObjArray *lleaves = at->GetListOfLeaves();
         if (lleaves == 0 || lleaves->GetEntries() == 0) {
            cerr<<"No leaves found in this ntuple!\n";
            exit(-2);
         }
         std::vector<int> distances;
         for (int i = 0; i < lleaves->GetEntries(); ++i) {
          TLeaf *aleafi = (TLeaf*)lleaves->At(i);
          int dist = levenshtein(s, aleafi->GetName());
          distances.push_back(dist);
         }

         int minDist = *std::min_element(distances.begin(), distances.end());
         int minIndex = std::distance(distances.begin(), std::min_element(distances.begin(), distances.end()));
         TLeaf *aleaf = (TLeaf*)lleaves->At(minIndex);
         if (aleaf == 0) { cerr<<"ERROR: no leaf matched for "<<s<<"\n"; exit(-124); }
         TBranch *ab = aleaf->GetBranch();
         std::string bc_name = ab ? ab->GetClassName() : "";
         std::string realstr = aleaf->GetName();
         std::string type_name = aleaf->GetTypeName();
         cout<< "User var:"<<s << " Ntuple var:"<<realstr<< "\t type:"<<type_name<< " \t dist:"<<minDist << " TTR addr:"<<m_ttreader<<"\n";
         if (minDist > maxTTRdist) {
           cerr <<"ERROR !!!"<< s << " is not a branch in this NTUPLE\n";
           exit(-123);
         }

         if (  type_name.find("loat") != std::string::npos ) {
             ttrdrF = new myTTreaderF( m_ttreader, realstr);
             ttrdr=ttrdrF;
         } else if (type_name.find("ouble") != std::string::npos ) {
             ttrdrD = new myTTreaderD( m_ttreader, realstr);
             ttrdr=ttrdrD;
         } else if (type_name.find("UInt") != std::string::npos ) {
             ttrdrU= new myTTreaderU ( m_ttreader, realstr);
             ttrdr=ttrdrU;
         } else if (type_name.find("nt") != std::string::npos ) {
             ttrdrI= new myTTreaderI ( m_ttreader, realstr);
             ttrdr=ttrdrI;
         } else if (type_name.find("ool") != std::string::npos ) {
             ttrdrB= new myTTreaderB ( m_ttreader, realstr);
             ttrdr=ttrdrB;
	 } else if (type_name.find("char") != std::string::npos ) {
	     ttrdrC= new myTTreaderC ( m_ttreader, realstr);
	     ttrdr=ttrdrC;
	 } else {
             cerr<<"Assuming Float for: "<< s<<"\n";
             ttrdrF = new myTTreaderF( m_ttreader, realstr);
             ttrdr=ttrdrF;
         }
}

FuncNode::FuncNode(double (*func)(dbxParticle* apart ), std::vector<myParticle*> input, std::string s, 
                         Node *objectNodea, std::string as,  Node *objectNodeb, Node *objectNodec, Node *objectNoded ){
        f=func;
        symbol=s;
        inputParticles=input; // type, index, string=ELE, crELE, ELEsr... and/or Node*objectNode
        myParticle apart;
        userObjectA=objectNodea;
        userObjectB=objectNodeb;
        userObjectC=objectNodec;
        userObjectD=objectNoded;
       DEBUG(" Received:"<<input.size() <<" particles for "<<s<<"\n");

      special_function=false;

      for (int i=0; i<input.size(); i++){
//     cout <<" Collection:"<<inputParticles[i]->collection<<" type:"<< inputParticles[i]->type<<" index:"<<inputParticles[i]->index<<"\n";
       DEBUG(" orig i:"<<input[i]->index);
       apart.index=input[i]->index;
       apart.type=input[i]->type;
       apart.collection=input[i]->collection;
       originalParticles.push_back(apart);
 //      cout <<"O Collection:"<<originalParticles[i].collection<<" type:"<< originalParticles[i].type<<" index:"<<originalParticles[i].index<<"\n";
      }
        left=NULL;
        right=NULL;
}
    
void FuncNode::Reset() {
        this->ResetParticles();
}

void FuncNode::getParticles(std::vector<myParticle *>* particles) {

        int size=particles->size();
        for (int i=0; i<inputParticles.size(); i++){
            DEBUG("FN getP i:"<<i<<" idx:"<<inputParticles[i]->index << " Coll:"<<inputParticles[i]->collection <<"\n");
            bool found=false;
            for(int j=0;j<size;j++){
                bool sameValue = inputParticles[i]->index==particles->at(j)->index && inputParticles[i]->collection==particles->at(j)->collection;
                // VALIDATION FIX: per-object placeholders (index 6213) are filled by the object loop: every term needs its own particle
                if (inputParticles[i]->index==6213 ? inputParticles[i]==particles->at(j) : sameValue)  // AHA BU !!!!!!!!!!!!!!
                {
                    found=true;break;
                }
            }

            if(!found){
                particles->push_back(inputParticles[i]);
            }
            }    
}

void FuncNode::getParticlesAt(std::vector<myParticle *>* particles, int index){
        DEBUG("FunctionNode particleAt giver, size: "<< inputParticles.size()<<" idx:"<<index<<"\n");
        particles->push_back(inputParticles[index]);
}

double FuncNode::evaluate(AnalysisObjects* ao) {
     DEBUG("\nIn function Node evaluate, #particles:"<< inputParticles.size() <<"\n");
     DEBUG("Now:"<<getStr()<<"\n");
     DEBUG("P_0 Type:"<<inputParticles[0]->type<<" collection:"
                      << inputParticles[0]->collection << " index:"<<inputParticles[0]->index<<"\n");
// all objects in *ao are as they were read from the file   // returns 1, hardcoded. see ObjectNode.cpp  
     if(userObjectA) { double retval=userObjectA->evaluate(ao); 
                       DEBUG("UOA RetVal:"<< retval  <<"\n");
                       int thistype=((ObjectNode*)userObjectA)->type;
                       string realname=((ObjectNode*)userObjectA)->name;
                       DEBUG("A t,n:"<<thistype<<" , "<< realname <<"\n");
                       for (int ipa=0; ipa<inputParticles.size(); ipa++){
                        DEBUG("T:"<<inputParticles[ipa]->type<<" idx:"<<inputParticles[ipa]->index<<"\n");
                        if (inputParticles[ipa]->type == thistype) inputParticles[ipa]->collection=realname;
                       }
                     } // replace collection if needed
     if(userObjectB) { userObjectB->evaluate(ao);
                       int thistype=((ObjectNode*)userObjectB)->type;
                       string realname=((ObjectNode*)userObjectB)->name;
                       DEBUG("B t,n:"<<thistype<<" , "<< realname <<"\n");
                       for (int ipa=0; ipa<inputParticles.size(); ipa++){
                        if (inputParticles[ipa]->type == thistype) inputParticles[ipa]->collection=realname;
                       }
                     } 
     if(userObjectC)  userObjectC->evaluate(ao); 
     if(userObjectD)  userObjectD->evaluate(ao); 
     if ( userObjectA || userObjectB || userObjectC || userObjectD ) DEBUG("UOs EVALUATED:"<< getStr() <<"\n");
     DEBUG("Now:"<<getStr()<<"\n");
     DEBUG("P_0 Type:"<<inputParticles[0]->type<<" collection:"
                      << inputParticles[0]->collection << " index:"<<inputParticles[0]->index<<"\n");


     bool failed=false;
     for (int kk=0; kk<inputParticles.size(); kk++){
      if (inputParticles[kk]->index < 0) failed=true;
     }
     if (failed) return 98765432.1;

     if (inputParticles[0]->index == 6213) {
      string base_collection2=inputParticles[0]->collection;
         int base_type2=inputParticles[0]->type;
         int ipart2_max=-1;
         bool constiloop=false;
       try {
                ipart2_max=collectionSize(ao, abs(inputParticles[0]->type), base_collection2);
                constiloop=(abs(inputParticles[0]->type)==21);
                if (ipart2_max<0)
                       std::cerr << "FN WRONG PARTICLE TYPE:"<<inputParticles[0]->type  
                                 << " index:"<<inputParticles[0]->index 
                                 << " collection:"<<inputParticles[0]->collection 
                                 << std::endl;
           } catch(...) {
//                    is it an object we can create?
//                    userObjectA->evaluate(ao); // returns 1, hardcoded. see ObjectNode.cpp
                            std::cerr << "YOU WANT A PARTICLE TYPE YOU DIDN'T CREATE:"<<base_collection2 <<" !\n";
                            _Exit(-1);
     }

        if (constiloop) { // basename: previous base object, name: new object
          for (int ipart=ipart2_max-1; ipart>=0; ipart--){ // loop over all particles, jets, in an event.
            TString konsname=base_collection2;
                    konsname+="_";
                    konsname+=ipart;
                    konsname+="c";
             string consname=(string)konsname;
             int constiCount =(ao->constits).find(consname)->second.size();
             DEBUG("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~for "<<consname<<" constituents size:"<<constiCount<<"\n");
           }
     }//constiloop



// now we know how many we want
        std::vector<myParticle*>  inputParticles1;
        std::vector<myParticle>  inputParticles0;
        for (int ip2=0; ip2 < ipart2_max; ip2++){
            myParticle * aparticle = new myParticle;
                         aparticle->type= base_type2;
                         aparticle->collection= base_collection2;
                         aparticle->index=ip2;
                         DEBUG( "index="<<ip2<<" ");
              inputParticles0.push_back(*aparticle);
              delete aparticle;
        }
        DEBUG("\n");
        double total=0;
        for (int ji=0; ji<inputParticles0.size(); ji++){
         inputParticles1.push_back( &inputParticles0[ji]);
         partConstruct(ao, &inputParticles1,&myPart);
         DEBUG("a particle constructed \t");
         double retval=(*f)(&myPart );
         DEBUG("yielded:" <<  retval<<"\n");    
         total+=retval;
         inputParticles1.clear();
        }
        inputParticles0.clear();
        DEBUG("FuncNode Sum:"<<total<<"\n");
        return total;
     } else {
//
      
//------------simply execute
      partConstruct(ao, &inputParticles, &myPart);
     }
     DEBUG("Particle constructed \t");
     return (*f)(&myPart );
     DEBUG(" .\n");
}

FuncNode::~FuncNode() {}

double Qof( dbxParticle* apart){
    double charge=apart->q();
    DEBUG(" q:"<<charge<<"\t");
    return charge;
}

double flavorof( dbxParticle* apart){
    double flavor=apart->Flavor();
    DEBUG(" flavor:"<<flavor<<"\t");
    return flavor;
}

double tau32of( dbxParticle* apart){
    double tau32=apart->Flavor();
    DEBUG(" tau32:"<<tau32<<"\t");
    return tau32;
}

double pdgIDof( dbxParticle* apart){
   double pdgID = apart->pdgID();
//   DEBUG(" pdgIDof:"<<pdgID<<"\t");
   return pdgID;
}

double IDXof( dbxParticle* apart){
   double IDX = apart->ParticleIndx();
   DEBUG(" IDXof:"<<IDX<<"\t");
   return IDX;
}

double Mof( dbxParticle* apart){
    double mass=(apart->lv()).M();
    DEBUG(" m:"<<mass<<"\t");
    return mass;
}

double Eof( dbxParticle* apart){
    double energy=(apart->lv()).E();
    DEBUG(" E:"<<energy<<"\t");
    return energy;
}

double Pof( dbxParticle* apart){
    double p=(apart->lv()).P();
    DEBUG(" P:"<<p<<"\t");
    return p;
}

double Pzof( dbxParticle* apart){
    double pz=(apart->lv()).Pz();
    DEBUG(" Pz:"<<pz<<"\t");
    return pz;
}
double Ptof( dbxParticle* apart){
    double pt=(apart->lv()).Pt();
    DEBUG(" Pt:"<<pt<<"\t");
    return pt;
}

double AbsEtaof( dbxParticle* apart){
    double aeta=fabs((apart->lv()).Eta() );
    DEBUG(" AEta:"<<aeta<<"\t");
    return aeta;
}

double Etaof( dbxParticle* apart){
    double eta=(apart->lv()).Eta();
    DEBUG(" Eta:"<<eta<<"\t");
    return eta;
}

double Thetaof( dbxParticle* apart){
    double theta=(apart->lv()).Theta();
    DEBUG("Theta:"<<theta<<"\t");
    return theta;
}

double Rapof( dbxParticle* apart){
    double rap=(apart->lv()).Rapidity();
    DEBUG(" Rap:"<<rap<<"\t");
    return rap;
}

double Phiof( dbxParticle* apart){
    double phi=(apart->lv()).Phi();
    DEBUG(" phi:"<<phi<<"\t");
    return phi;
}

double PtConeof( dbxParticle* apart){
    double ptc=apart->PtCone();
    DEBUG(" PTC:"<<ptc<<"\t");
    return ptc;
}
double EtConeof( dbxParticle* apart){
    double etc=apart->EtCone();
    DEBUG(" ETC:"<<etc<<"\t");
    return etc;
}

double Z0of( dbxParticle* apart){
    double etc=apart->ZZero();
    DEBUG(" ETC:"<<etc<<"\t");
    return etc;
}

double isBTag( dbxParticle* apart){
    bool Bval=((apart)->isTight())&1; //
    DEBUG(" BTAG:"<<Bval<<"\t");
    return Bval;
}
double isTauTag( dbxParticle* apart){
    bool Tval=((apart)->isTight())&2; //
    DEBUG(" TauTAG:"<<Tval<<"\t");
    return Tval;
}

//----------for electron and muons
double dzof( dbxParticle* apart){
    double dz=999;
    int ka=apart->nAttribute();
    if (ka>0) dz=apart->Attribute(0) ;
    DEBUG(" dz:"<<dz<<"\t");
    return dz;
}
double edzof( dbxParticle* apart){
    double dz=999;
    int ka=apart->nAttribute();
    if (ka>0) dz=apart->Attribute(4) ;
    DEBUG(" edz:"<<dz<<"\t");
    return dz;
}
double edxyof( dbxParticle* apart){
    double dxy=999;
    int ka=apart->nAttribute();
    if (ka>1) dxy=apart->Attribute(3) ;
    DEBUG(" edxy:"<<dxy<<"\t");
    return dxy;
}
double dxyof( dbxParticle* apart){
    double dxy=999;
    int ka=apart->nAttribute();
    if (ka>1) dxy=apart->Attribute(1) ;
    DEBUG(" dxy:"<<dxy<<"\t");
    return dxy;
}
double vzof( dbxParticle* apart){ 
   double v=apart->Attribute(4);
   DEBUG(" vert z of:"<<v<<"\t");
   return v;
}
double vyof( dbxParticle* apart){ 
   double v=apart->Attribute(5);
   DEBUG(" vert y of:"<<v<<"\t");
   return v;
}
double vxof( dbxParticle* apart){ 
   double v=apart->Attribute(6);
   DEBUG(" vert x of:"<<v<<"\t");
   return v;
}
double vtof( dbxParticle* apart){ 
   double v=apart->Attribute(7);
   DEBUG(" vert t of:"<<v<<"\t");
   return v;
}
double vtrof( dbxParticle* apart){ 
   double vx=apart->Attribute(6);
   double vy=apart->Attribute(5);
   double v=sqrt(vx*vx+vy*vy);
   DEBUG(" vert tr of:"<<v<<"\t");
   return v;
}
double CCountof( dbxParticle* apart){
   double v=apart->Attribute(9) - apart->Attribute(8)+1;
   DEBUG("# Children :"<<v<<"\n");
   return v;
}

double daughterx( dbxParticle* apart) {
   double v=apart->Attribute(10);
   DEBUG("GEN daughter X variable"<<v<<"\n");
   return v;
}

double daughtery( dbxParticle* apart) {
   double v=apart->Attribute(11);
   DEBUG("GEN daughter Y variable"<<v<<"\n");
   return v;
}

double genpartidxof( dbxParticle* apart){
   double v=apart->Attribute(5);
   DEBUG(" genPartIdx:"<<v<<"\t");
   return v;
}

double isTight(dbxParticle* apart){
    return 1*(int)(apart->isTight()&1);
}
double isMedium(dbxParticle* apart){
    return 1*(int)apart->isMedium();
}
double isLoose(dbxParticle* apart){
    return 1*(int)apart->isLoose();
}


double MiniIsoVarof( dbxParticle* apart){
 return apart->Attribute(3); // TO BE REVIEWED
}
double AbsIsoVarof( dbxParticle* apart){
 return apart->Attribute(4); // TO BE REVIEWED
}

double specialf( dbxParticle* apart){
// cout << "we got:"<< apart->Attribute(apart->nAttribute() -1)<<"\n";
 return apart->Attribute(apart->nAttribute() -1);
}

//------------------------------
double nbfof( dbxParticle* apart){
    int nbf=(apart->isTight() % 100 ); // modulo 100 to remove possible tau tags
    DEBUG("NBJ:"<<nbf<<"\n");
    return nbf;
}
