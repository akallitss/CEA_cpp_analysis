#include<stdlib.h>
#include<time.h>
#include<string>
#include<algorithm>
#include<stdint.h>
#include<string.h>
#include<iostream>
#include<iomanip>
#include<vector>
#include<math.h>
#include<fstream>
#include"readLeCroyBinary.h"

// #include "PathNames.h"
#include <MyFunctions.h>
#include <TROOT.h>
#include <TTree.h>
#include <TFile.h>
#include <TH1.h>
#include <TMath.h>
#include <TSystem.h>

using namespace std;

void printWavedesc(wavedesc);

int main(int argc, char *argv[]){
  if(argc < 3){
    fprintf(stderr, "\nSyntax: %s \n%s <runNo> <scopeNo> %s \n\n",KRED, argv[0],KRESET);
    return 1;
  }
  
  // define the names of the channels
  char BaseName[4][100];
  for (int i=0;i<4;i++)
    //       sprintf(BaseName[i],"C%dTrace",i+1);
    sprintf(BaseName[i],"C%d",i+1);
  
  // define data folder path. Base path is fixed, the top folder is given as first argument
  char basedatapath[1000];
  char basedirname[1000];
  char outdirname[1000];
  char dirname[2000];
  char ofname[3000];
  char fnametmp[10000];  
  char fname[4][1000];
  
  int active[]={1,1,1,1};   ///if 1 then the Channel is active
  
  char rtype[1000];
  strcpy(rtype,RUN_TYPE);
  
  int runNo = atoi(argv[1]);
  int poolNo = atoi(argv[2]);
  int srsCh = 0; 
//   if (argc > 3)
//     srsCh = atoi(argv[3]);

//   if (srsCh<0 || srsCh>4)
//   {
//      cout<<KRED<<"Attention! Channel # "<<srsCh<<" has been defined as SRS event number.\n"<<KBLU<<"Please choose osciloscope channels 1,2,3,4 or 0 for no SRS event number."<<KRESET<<endl;
//      return srsCh;
//   }

  string filetype = "";
  if (argc > 3)
  {
    filetype.assign(argv[3]);
  }
  
  
//  cout <<argv[4]<<"###"<<filetype<<endl;;
//   int runNo=1;
//   if (argc > 2)
//     runNo = atoi(argv[2]);
  
  if (poolNo==0)
	sprintf(basedatapath,"%s/GDD",DATA_PATH_NAME);
 else
    sprintf(basedatapath,"%s/Pool%d",DATA_PATH_NAME,poolNo);
    
//     sprintf(basedatapath,"%s",argv[3]);
  
  sprintf(basedirname,"%s",WORK_DIR_NAME);
  sprintf(outdirname,"%s",OUT_DIR_NAME);
  
  char command[10000];
  int vm=275,vd=500,vpm=12;
  float Rd,dgap;
  
  if (runNo>=RUNMIN && runNo<=RUNMAX)
    {
      char afile[2000]; 
      sprintf(afile,"%s/tmp/tmpfile_Run%03d_Pool%d_%d.tmp",basedirname,runNo,poolNo,(int)gSystem->GetPid());  /// unique name: jobs can run in parallel
      FILE *ftmp=fopen(afile,"w");
      if (ftmp == NULL)
	{
	  cout<<afile<<" can not be created. Probablly the directory '"<<basedirname<<"/tmp/' does not exit. Exiting..."<<endl;
	  exit (-12);
	}
      fclose(ftmp);
//       sprintf(command,"cd %s\nls -d S%03d-%02d*/ > %s",basedatapath,srsCh,runNo,afile);
	sprintf(command,"cd %s/\nls -d Run%03d%s/ > %s",basedatapath,runNo,filetype.data(),afile);
      int tst=system(command);
      cout<<BLUE<<"executing:\n"<<command<<endl<<"returned: "<<tst<<endl;
      if (tst !=0)
	{
	  cout<<KMAG<<"\""<<command<<"\""<<endl<<"returned: "<<tst<<endl;
          if (poolNo==0)
 	     cout<<KCYN<<"Probably run # "<<runNo<<" , GDD was not found in directory "<<basedatapath<<endl<<"Exiting..."<<KRESET<<endl;
          else 
 	     cout<<KCYN<<"Probably run # "<<runNo<<" , Pool"<<srsCh<<" was not found in directory "<<basedatapath<<endl<<"Exiting..."<<KRESET<<endl;
	  return tst;
	}
      ftmp=fopen(afile,"r");
      if (fgets(fnametmp,200,ftmp) == NULL)
	{
	  cout<<KMAG<<"Failed to read the filename for run # "<<runNo<<" , Pool"<<srsCh<<" at "<<basedirname<<endl<<"Exiting..."<<KRESET<<endl;
	  return -2;
	}
      int rtmp=0,dtmp=0;
      char ftypetmp[500];
      strcpy(ftypetmp,"");
      float L;
      replaceEOL(fnametmp);
      cout<<"Folder name = |"<<fnametmp<<"|"<<endl;
      int stst = sscanf(fnametmp,"Run%3d%30[^ /,\n\t]",&rtmp,ftypetmp);
      //       int stst = sscanf(fnametmp,"S%03d-%d-%d-%3f-%3f%30s",&rtmp,&vm,&vd,&Rd,&dgap,ftypetmp);
      cout <<KGRN<<"___________________________________________________\n\narguments read = "<<stst<<endl;
      filetype.assign(ftypetmp);
      cout<<"run = "<<rtmp<<" ("<<runNo<<")"<<endl;
      cout<<"amplifier = "<<dtmp<<endl;
      srsCh=dtmp;
      cout<<"Vm = "<<vm<<endl;
      cout<<"Vd = "<<vd<<endl;
//       cout<<"Vpm = "<<vpm<<endl;
//       cout<<"distance = "<<Rd<<endl;
//       cout<<"Drift gap = "<<dgap<<endl;
      if (stst>1) 
	cout<<"filetype = "<<filetype<<""<<endl;
      fclose(ftmp);
      sprintf(command,"rm %s\n",afile);
      tst=system(command);
    }
  else
    {
      cout<<KRED<<"Run No = "<<runNo <<", available runs: "<<RUNMIN<<" - "<<RUNMAX<<endl;
      return (-2);
    }
  cout<<KRESET;
  
  const char *ftype = filetype.c_str();  /// add here any directory supplement
  
  
  char mesh[100];
  sprintf(mesh,"%d",vm);
  char drift[100];
  sprintf(drift,"%d",vd);
  
  int drft;
  sscanf(drift,"%d",&drft);
  
  const int MaxFiles = 100000;
  const int MAXSEG = 10000;
  
  cout <<KCYN<<"*****************************************\n\nStarting the .trc to root tree conversion ..."<< endl;  
  int runb = 0;
  sprintf(dirname,"%s/Run%03d",basedatapath,runNo);
  
  if (runb)
    strcat(dirname,"b"); 

  if (strlen(ftype)>1)
    strcat(dirname,ftype);
  
  
  cout<<"\nSearching for files at directory: "<<dirname<<endl<<endl;
  cout<<KRESET;
  cout<<KBLU;
  /// create an ascii file (files.txt) that will contain all the filenames that will be analysed.
  /// make sure that the file does not exist by over-writing and deleting it.
  for (int i=0;i<4;i++)
    {
      sprintf(fname[i],"%s/tmp/files_Run%03d_Pool%d_%d_C%d.txt",basedirname,runNo,poolNo,(int)gSystem->GetPid(),i+1);
      cout <<"    Creating file list: |"<< fname[i]<<"|"<<endl;  
      FILE *ftmp=fopen(fname[i],"w");
      if (ftmp == NULL)
	{
	  cout<<KRED<<"Failed to write in directory "<<basedirname<<endl<<"Exiting..."<<KRESET<<endl;
	  return -5;
	}
      fclose(ftmp);
      sprintf(command,"rm %s\n",fname[i]);
      int tst=system(command);
      sprintf(command,"ls %s/ | grep C%d | grep .trc > %s\n",dirname,i+1,fname[i]);
       cout <<"executing \n"<< command<<endl;
      tst=system(command);
    }
    
    cout <<"\n    File lists have been created!\n"<< endl;  
    cout<<KRESET;

/// clean up names and count the number of files per channel    
    vector<string> fnames[4];
    int nfiles[4]={0,0,0,0};
    int nfilestot=0;
    FILE *infile[4];
    
    for (int i=0; i<4; i++)
      infile[i]=fopen(fname[i],"r");
    //   FILE *infile2=fopen(fname2,"r"); 
    int Ndetectors = 0;
    
    while (nfilestot<MaxFiles)
      { 
	int tst = 0;
	///start processing the data files. 
	for (int i=0;i<4;i++)
	  {
	    if (fgets(fnametmp,200,infile[i]) == NULL ) continue;
	    //        cout<<"pulse 1 = #"<<fnametmp<<endl;
	    if (strlen(fnametmp)>1)
	      {
		//         cout<<"pulse 1 = "<<fnames[nfiles]<<" - pulse 2 = "<<fnames2[nfiles]<<endl;
		replaceEOL(fnametmp);
		fnames[i].push_back(fnametmp);
		nfiles[i]++;
		tst++;
	      }
	  }
	if (tst>0)
	  nfilestot++;
	else
	  break;
      }
//     cout <<endl;
    for (int i=0;i<4;i++)
      {
	if (infile[i])
	  fclose(infile[i]);
	remove(fname[i]);
	if (nfiles[i] > 0) {
	  cout <<KGRN<<"C"<<i+1<<" : found "<<nfiles[i]<<" files"<< endl;
	  Ndetectors++;
	  active[i]=1;
	}
	else { 
	  cout<<KRED<<"C"<<i+1<<" : No files found at "<<dirname<<endl;  
	  active[i]=0;
	}
      }
    
    if (Ndetectors<=0)
      {
	cout<<KRED<<"No binary (*.trc) files found in the directory "<<dirname<<" for any of the channels.\n Exiting..."<<endl;
	return (-4);
      }
    /// Alignement of filenames (this is done by defining an offset in case not all filelists start from 0;)
    cout<<KRESET;
    
    char namebase[1000];
    int maxf[]={0,0,0,0};
    int minf[]={0,0,0,0};
    for (int ci=0; ci<4; ci++) 
      {
	if (!active[ci]) continue; 
	
	strcpy(fnametmp,fnames[ci][0].c_str()); 
	
	if ( strlen(fnametmp) > 0 ) 
	  sprintf(namebase,"%s",&fnametmp[2]);
	namebase[strlen(namebase)-9]='\0';
      }
    
    cout<<"\nnamebase = " <<namebase<<endl;
    for (int ci=0; ci<4; ci++) 
      {
	if (!active[ci])
	{ 
	  maxf[ci]=-1;
	  minf[ci]=99999999;
	  continue; 
	}
	
	strcpy(fnametmp,fnames[ci][0].c_str()); 
	sprintf(command,"C%d%s%%05d.trc",ci+1,namebase);
	//      cout<<command<<endl;
	sscanf(fnametmp,command,&minf[ci]);
	cout<<KBLU<<"minf("<<ci<<") = "<<minf[ci]<<"\t\t";
	strcpy(fnametmp,fnames[ci][nfiles[ci]-1].c_str()); 
	sprintf(command,"C%d%s%%05d.trc",ci+1,namebase);
	//      cout<<command<<endl;
	sscanf(fnametmp,command,&maxf[ci]);
	cout<<"maxf("<<ci<<") = "<<maxf[ci]<<endl;
      }

    int fnamemin = TMath::MinElement(4,minf);
    int fnamemax = TMath::MaxElement(4,maxf);
    
    int fileoffset[]={0,0,0,0};
    int sumoffset=0;
    cout<<"file offset = [ ";
    for (int i=0;i<4;i++)
    {
       fileoffset[i]=minf[i]-fnamemin;
       sumoffset+=fileoffset[i];
       cout<<fileoffset[i]<<" ";
    }
    cout<<"]" << endl;
    if (sumoffset>0)
    {
//          cout<<RED<<"OPENING file "<<ofname<<" in OVERWRITE mode!"<<RESET_COLOR<<endl;
         cout<<RED<<"Attention!!!\n File numbering does not start with the same offfset for all channels. Try to align by changing the numbering..."<<RESET_COLOR<<endl<<endl;
    }
    cout<<KRESET;  
    
    nfilestot = fnamemax - fnamemin + 1; /// correction for possibly missing files

    if (Ndetectors<=0)  return (-1);
    
    /// create output rootfile    
    
    
    /// waveform buffers used by the output branches. They are released automatically at the end.
    const int MAXPOINTS = 200000;
    vector<double> amplC[4];
    for (int i=0; i<4; i++)
      if (active[i]) amplC[i].resize(MAXPOINTS);

    int evNo = 0;
    int spoints[]={0,0,0,0};
    int tchan = -1;
    for (int i=3; i>=0; i--)   /// first active channel: defines the event time and the number of segments
      if (active[i]) tchan = i;
    char date[40];
    unsigned long long int epoch;
    unsigned long long int nn;
    double dt;
        
//     sprintf(ofname,"%s/dataTrees/Run%03d-Pool%d-%d",basedirname,runNo,poolNo,srsCh);
    sprintf(ofname,"%s/dataTrees/Run%03d-Pool%d",outdirname,runNo,poolNo);
    if (strlen(filetype.c_str())>1)
      sprintf(ofname+strlen(ofname),"-%s",filetype.c_str());
        
//     if (runb)
//       sprintf(basedirname,"%sb",basedirname); 
//     if (strlen(ftype)>1)
//       sprintf(basedirname,"%s%s",basedirname,ftype);
    
    sprintf(ofname+strlen(ofname),"_%s_tree.root",rtype);
    cout <<KMAG<<"\n\nCreating root file "<<ofname<<endl<<endl;
    cout<<KRESET;
    
    TFile *ofile = new TFile(ofname,"RECREATE");
    if (ofile->IsZombie())
    {
      cout<<KRED<<"Output file "<<ofname<<" can not be created. Exiting..."<<KRESET<<endl;
      delete ofile;
      return -6;
    }
    
    
    double t0[]={0.,0.,0.,0.};          /// trigTime - trigOffset [s] (-1 for files with a single segment)
    double trigTime[]={0.,0.,0.,0.};    /// time of the trigger since the first trigger of the file [s]
    double trigOffset[]={0.,0.,0.,0.};  /// time of the first sample with respect to the trigger [s]
    double gain[]={0.,0.,0.,0.};
    double offset[]={0.,0.,0.,0.};
    double rmax[]={0.,0.,0.,0.};
    double rmin[]={0.,0.,0.,0.};
    int channelCoupling[4]={0,0,0,0};
    
    char treename[200];
    sprintf(treename,"TreeWithRawData");
    char treetitle[200];
    sprintf(treetitle,"Raw data tree");
    int bufsize = 256000*8;

    TTree::SetMaxTreeSize(10000000000000LL);   /// 10 TB. The default is 100 GB: for longer runs ROOT would close the file and continue in a new one
    TTree &tree = *(new TTree(treename,treetitle));   /// owned and deleted by ofile
    int npoints;
    tree.Branch("npoints", &npoints, "npoints/I",bufsize);
    tree.Branch("eventNo", &evNo, "eventNo/I",bufsize);
//     tree.Branch("t1", &t1, "t1/D");
//     tree.Branch("t2", &t2, "t2/D");
//     tree.Branch("t3", &t3, "t3/D");
    tree.Branch("t0", t0, "t[4]/D",bufsize);
    /// The sampling clock is not in phase with the trigger and this phase is different for each channel!
    /// The time of sample k of channel i with respect to the trigger is  k*dt + trigOffset[i]
    tree.Branch("trigTime", trigTime, "trigTime[4]/D",bufsize);
    tree.Branch("trigOffset", trigOffset, "trigOffset[4]/D",bufsize);
    tree.Branch("gain", gain, "gain[4]/D",bufsize);
    tree.Branch("offset", offset, "offset[4]/D",bufsize);
    tree.Branch("rmax", rmax, "rmax[4]/D",bufsize);
    tree.Branch("rmin", rmin, "rmin[4]/D",bufsize);
    tree.Branch("channelCoupling", channelCoupling, "channelCoupling[4]/I");
    
    tree.Branch("dt", &dt, "dt/D",bufsize);
    tree.Branch("epoch", &epoch, "epoch/l",bufsize);
    tree.Branch("nn", &nn, "nn/l",bufsize);
    tree.Branch("date", date, "date/C",bufsize);

//     tree.Branch("c1ampl", c1, "c1ampl[npoints]/D");
//     tree.Branch("c2ampl", c2, "c2ampl[npoints]/D");
//     tree.Branch("c3ampl", c3, "c3ampl[npoints]/D");
    

    for (int i=0;i<4; i++)
      {
	
	if (!active[i]) continue;
	 
	TString channel = TString::Itoa(i+1,10);
	
	//    tree.Branch("npoints", &spoints2, "npoints/I");
	TString bname = "npoints"+channel;
	TString btype = bname+"/I";
	tree.Branch(bname, &spoints[i], btype);
	//    cout<<bname<<" --- "<<btype <<endl;
	
	bname = "amplC"+channel;
	btype = bname+"[npoints"+channel+"]/D";
	tree.Branch(bname, amplC[i].data(), btype);
	//     cout<<bname<<" --- "<<btype <<endl;
      }
    cout<<KBLU<<"Start data processing...\n"<<endl;
    cout<<KRESET;

    /// Buffers for the contents of the .trc files. Declared outside the loop, so that the memory is allocated only once.
    wavedesc desc[4];
    vector<double> triggerTime[4], triggerOffset[4];
    vector<int16_t> wave[4];
    int errorcode = 0;

    for(int ev = fnamemin; ev <= fnamemax && errorcode==0; ev++)
      {
	/// open the files of all the channels. If one is missing skip this file number for all of them.
	FILE *inf[4]={NULL,NULL,NULL,NULL};
	bool skipfile = false;
	for (int ci=0;ci<4;ci++)
	{
	  if (!active[ci]) continue;
	  snprintf(fnametmp,sizeof(fnametmp),"%s/C%d%s%05d.trc",dirname,ci+1,namebase,ev+fileoffset[ci]);
	  inf[ci]=fopen(fnametmp,"rb");
	  if (inf[ci]==NULL)
	  {
	    cerr <<KRED<< "Error: "<< fnametmp<<" file could not be opened. Skipping files # "<< ev <<" !!!" <<KRESET<< endl;
	    skipfile = true;
	    break;
	  }
	}

	for (int ci=0;ci<4;ci++)
	{
	  if (inf[ci]==NULL) continue;
	  if (!skipfile && errorcode==0)
	  {
	    int tmp = readLeCroyBinary(inf[ci], &desc[ci], &triggerTime[ci], &triggerOffset[ci], &wave[ci]);
	    if (tmp!=0)
	    {
	      cerr <<KMAG<< "Unknown format or incomplete file: C"<<ci+1<<" , file # "<<ev+fileoffset[ci]<<" , error "<< tmp <<KRESET<< endl;
	      errorcode = 1;
	    }
	  }
	  fclose(inf[ci]);
	}
	if (errorcode) break;
	if (skipfile)
	{
	  cout<<KRED<<"Skipping files "<<ev<<"..."<<KRESET<<endl;
	  continue;
	}

	/// all the channels must come from the same acquisition
	const wavedesc &ref = desc[tchan];
	for (int ci=0;ci<4;ci++)
	{
	  if (!active[ci]) continue;
	  const wavedesc &d = desc[ci];
	  if (d.trigger_time_Y != ref.trigger_time_Y || d.trigger_time_M != ref.trigger_time_M || d.trigger_time_D != ref.trigger_time_D
	   || d.trigger_time_h != ref.trigger_time_h || d.trigger_time_m != ref.trigger_time_m || fabs(d.trigger_time_s - ref.trigger_time_s) > 1.e-3
	   || d.wave_array_count != ref.wave_array_count || d.subarray_count != ref.subarray_count || d.horizontal_interval != ref.horizontal_interval)
	  {
	    cerr <<KRED<< "Not compatible files: C"<<tchan+1<<" and C"<<ci+1<<" , file # "<<ev<<KRESET<< endl;
	    errorcode = 1;
	  }
	  gain[ci] = d.vertical_gain;
	  offset[ci] = d.vertical_offset;
	  rmax[ci] = d.max_value*gain[ci]-offset[ci];
	  rmin[ci] = d.min_value*gain[ci]-offset[ci];
	  channelCoupling[ci] = d.vert_coupling;
	  spoints[ci] = d.wave_array_count/d.subarray_count;
	  if (spoints[ci] > MAXPOINTS)
	  {
	    cerr <<KRED<< "Too many points per waveform: "<<spoints[ci]<<" > "<<MAXPOINTS<<KRESET<< endl;
	    errorcode = 1;
	  }
	}
	if (errorcode) break;

	const int II = ref.subarray_count; /// number of events per file! == SEGMENTS
	npoints = spoints[tchan];
	dt = ref.horizontal_interval;

	/// date and time of the first trigger: the same for all the events of the file
	sprintf(date, "%04d/%02d/%02d_%02d:%02d:%02d", (int)ref.trigger_time_Y, (int)ref.trigger_time_M, (int)ref.trigger_time_D, (int)ref.trigger_time_h, (int)ref.trigger_time_m, (int)ref.trigger_time_s);
	date[19] = 0;
	struct tm tim;
	memset(&tim,0,sizeof(tim));
	strptime(date, "%Y/%m/%d_%H:%M:%S", &tim);
	tim.tm_isdst = -1;   /// let mktime find out if it is summer time
	epoch = (unsigned long long int) mktime(&tim);
	epoch = epoch - rootConv + unixConv;//to pass from root times to unix time
	double intpart;
	const double secfile = modf(ref.trigger_time_s,&intpart) + ref.horizontal_offset;

	for(int ii = 0; ii < II; ii++)
	  {
	    for (int ci=0;ci<4;ci++)
	    {
	      if (!active[ci])
	      {
	        if (II<=1) t0[ci] = -1;
	        continue;
	      }
	      trigTime[ci] = triggerTime[ci][ii];
	      trigOffset[ci] = triggerOffset[ci][ii];
	      t0[ci] = II>1 ? trigTime[ci] - trigOffset[ci] : -1;

	      const int16_t *w = wave[ci].data() + (size_t)ii*spoints[ci];
	      double *ampl = amplC[ci].data();
	      const float vgain = desc[ci].vertical_gain;
	      const float voffset = desc[ci].vertical_offset;
	      for(int kk = 0; kk < spoints[ci]; kk++)
	        ampl[kk] = w[kk]*vgain - voffset;
	    }

	    double sec = secfile + t0[tchan];  /// here we add the DT of the extra segments!!!!!!  Use the time of the first active segment
	    nn = (unsigned long long int) (sec*1e9);//to pass it to ns

	    if (npoints > 800 && evNo % 400 == 0)
	      cout<<KGRN<<"File:"<<setw(4)<<ev<<"/"<<nfilestot<<"  event:"<< setw(5)<<evNo<<" frame: "<< setw(3)<<ii<<"/"<<II<<"  "<<endl;
	    if (evNo==10)
	    {
	      cout<<KYEL;
	      cerr<<KYEL<<endl;
	      tree.OptimizeBaskets(100000000,1.1,"d" );
	      cout<<KRESET;
	    }
	    if (tree.Fill() < 0)
	    {
	      cerr <<KRED<< "Error while writing event "<<evNo<<" in "<<ofname<<" . Disk full?"<<KRESET<< endl;
	      errorcode = 2;
	      break;
	    }
	    evNo++;
	  }//for ii, events per file
      }//end for ev

    cout<<KRESET<<endl;
    /// always close the file properly, also after an error, so that the events converted so far are not lost
    if (ofile->Write("",TObject::kOverwrite) <= 0 || ofile->TestBit(TFile::kWriteError))
    {
      cerr <<KRED<< "Error while writing "<<ofname<<KRESET<< endl;
      errorcode = 2;
    }
    ofile->Close();   /// deletes also the tree
    delete ofile;

    if (errorcode)
    {
      cerr <<KRED<< "\nATTENTION!!! The conversion stopped after "<<evNo<<" events, because of the error above. The file "<<ofname<<" is INCOMPLETE!"<<KRESET<< endl;
      return errorcode;
    }
    cout<<KGRN<<evNo<<" events converted"<<KRESET<<endl;
    cerr <<flush<<"\rDone\n";
    cout<<KRESET<<endl;

    sprintf(command,"cd %s\n ./makeTree %d %d \n",CODEDIR, runNo, poolNo);
    cout<<"Executing "<<command<<endl;
//     tstt = system(command);
    cout<<"Creation of processed data tree has started! Will sleep for 20 sec before exiting!"<<endl;
    
    int nsec = 3;
    for (int i=0;i<nsec;i++)
    {
      cout<<"\rexit in "<<nsec-i<<"... "<<flush;
      gSystem->Sleep(1000);
    }
    cout<<"\nBye!"<<endl;
    sprintf(command,"cd %s/Bin2Tree \n",CODEDIR);
//     cout<<"Executing "<<command<<endl;
    return 0;
}

/// Reads one LeCroy .trc file. Returns 0 if everything is OK.
///   triggerTime   : time of each trigger since the first one [s]
///   triggerOffset : time of the first sample of each segment with respect to its trigger [s]
///   wave          : the ADC values of all the segments, one after the other
/// The arrays are read in blocks and the vectors keep their memory from file to file.
int readLeCroyBinary(FILE * file, wavedesc * desc, vector<double> * triggerTime, vector<double> * triggerOffset, vector<int16_t> * wave){
    /// the WAVEDESC block starts after a short header ("#9000000000")
    char start[1024];
    const size_t nstart = fread(start, 1, sizeof(start), file);
    const char name[] = "WAVEDESC";
    const char *found = search(start, start+nstart, name, name+8);
    if (found == start+nstart) return 1;
    const long posWavedesc = found - start;

    //BEGIN OF WAVEDESC BLOCK
    if (fseek(file, posWavedesc, SEEK_SET) != 0) return 2;
    if (fread(desc, sizeof(wavedesc), 1, file) != 1) return 2;
    if (desc->comm_order1 != 1) return 7;   /// only little endian files (COMM_ORDER = LOFIRST) are supported
    if (desc->subarray_count < 1 || desc->wave_array_count < desc->subarray_count) return 8;
    //END OF WAVEDESC BLOCK

    const size_t nseg = desc->subarray_count;
    const size_t npts = desc->wave_array_count;

    //BEGIN OF TRIGTIME ARRAY BLOCK: pairs of (trigger time, trigger offset). It exists only for files with many segments
    triggerTime->resize(nseg);
    triggerOffset->resize(nseg);
    const long posTrigtime = posWavedesc + (long)desc->wave_descriptor + desc->user_text;
    if (nseg > 1) {
        if ((size_t)desc->trigtime_array < nseg*2*sizeof(double)) return 3;
        vector<double> pairs(2*nseg);
        if (fseek(file, posTrigtime, SEEK_SET) != 0) return 3;
        if (fread(pairs.data(), sizeof(double), 2*nseg, file) != 2*nseg) return 4;
        for (size_t ii = 0; ii < nseg; ii++) {
            (*triggerTime)[ii] = pairs[2*ii];
            (*triggerOffset)[ii] = pairs[2*ii+1];
        }
    }
    else {
        (*triggerTime)[0] = 0.;
        (*triggerOffset)[0] = desc->horizontal_offset;
    }
    //END OF TRIGTIME ARRAY BLOCK

    //BEGIN OF DATA_ARRAY_1 ARRAY BLOCK
    if (fseek(file, posTrigtime + desc->trigtime_array + desc->ris_time_array, SEEK_SET) != 0) return 5;
    wave->resize(npts);
    if (desc->comm_type1 == 1) {        /// 16 bit samples
        if (fread(wave->data(), sizeof(int16_t), npts, file) != npts) return 6;
    }
    else if (desc->comm_type1 == 0) {   /// 8 bit samples
        vector<int8_t> bytes(npts);
        if (fread(bytes.data(), sizeof(int8_t), npts, file) != npts) return 6;
        copy(bytes.begin(), bytes.end(), wave->begin());
    }
    else return 9;
    //END OF DATA_ARRAY_1 ARRAY BLOCK

    return 0;
}

void printWavedesc(wavedesc desc){
    cerr << "descriptor_name\t" << desc.descriptor_name << "\n";
    cerr << "template_name\t" << desc.template_name << "\n";
    cerr << "comm_type1\t" << (int)desc.comm_type1 << "\n";
    cerr << "comm_type2\t" << (int)desc.comm_type2 << "\n";
    cerr << "comm_order1\t" << (int)desc.comm_order1 << "\n";
    cerr << "comm_order2\t" << (int)desc.comm_order2 << "\n";
    cerr << "wave_descriptor\t" << desc.wave_descriptor << "\n";
    cerr << "user_text\t" << desc.user_text << "\n";
    cerr << "res_desc1\t" << desc.res_desc1 << "\n";
    cerr << "trigtime_array\t" << desc.trigtime_array << "\n";
    cerr << "ris_time_array\t" << desc.ris_time_array << "\n";
    cerr << "res_array1\t" << desc.wave_array_1 << "\n";
    cerr << "wave_array_1\t" << desc.wave_array_1 << "\n";
    cerr << "wave_array_2\t" << desc.wave_array_2 << "\n";
    cerr << "res_array2\t" << desc.res_array2 << "\n";
    cerr << "res_array3\t" << desc.res_array3 << "\n";
    cerr << "instrument_name\t" << desc.instrument_name << "\n";
    cerr << "instrument_number\t" << desc.instrument_number << "\n";
    cerr << "trace_label\t" << desc.trace_label << "\n";
    cerr << "reserved1\t" << desc.reserved1 << "\n";
    cerr << "reserved2\t" << desc.reserved2 << "\n";
    cerr << "wave_array_count\t" << desc.wave_array_count << "\n";
    cerr << "pnts_per_screen\t" << desc.pnts_per_screen << "\n";
    cerr << "first_valid_pnt\t" << desc.first_valid_pnt << "\n";
    cerr << "last_valid_pnt\t" << desc.last_valid_pnt << "\n";
    cerr << "first_point\t" << desc.first_point << "\n";
    cerr << "sparsing_factor\t" << desc.sparsing_factor << "\n";
    cerr << "segment_index\t" << desc.segment_index << "\n";
    cerr << "subarray_count\t" << desc.subarray_count << "\n";
    cerr << "sweeps_per_acq\t" << desc.sweeps_per_acq << "\n";
    cerr << "points_per_pair\t" << desc.points_per_pair << "\n";
    cerr << "pair_offset\t" << desc.pair_offset << "\n";
    cerr << "vertical_gain\t" << desc.vertical_gain << "\n";
    cerr << "vertical_offset\t" << desc.vertical_offset << "\n";
    cerr << "max_value\t" << desc.max_value << "\n";
    cerr << "min_value\t" << desc.min_value << "\n";
    cerr << "nominal_bits\t" << desc.nominal_bits << "\n";
    cerr << "nom_subarray_count\t" << desc.nom_subarray_count << "\n";
    cerr << "horizontal_interval\t" << desc.horizontal_interval << "\n";
    cerr << "horizontal_offset\t" << desc.horizontal_offset << "\n";
    cerr << "pixel_offset\t" << desc.pixel_offset << "\n";
    cerr << "vertunit\t" << desc.vertunit << "\n";
    cerr << "horunit\t" << desc.horunit << "\n";
    cerr << "horiz_uncertainty\t" << desc.horiz_uncertainty << "\n";
    cerr << "trigger_time\t" << desc.trigger_time_Y << "/" << (int)desc.trigger_time_M << "/" << (int)desc.trigger_time_D << " " << (int)desc.trigger_time_h << ":" << (int)desc.trigger_time_m << ":" << desc.trigger_time_s << "\n";
    cerr << "trigger_time_r\t" << desc.trigger_time_r << "\n";
    cerr << "acq_duration\t" << desc.acq_duration << "\n";
    cerr << "record_type\t" << desc.record_type << "\n";
    cerr << "processing_done\t" << desc.processing_done << "\n";
    cerr << "reserved5\t" << desc.reserved5 << "\n";
    cerr << "ris_sweeps\t" << desc.ris_sweeps << "\n";
    cerr << "timebase\t" << desc.timebase << "\n";
    cerr << "vert_coupling\t" << desc.vert_coupling << "\n";
    cerr << "probe_att\t" << desc.probe_att << "\n";
    cerr << "fixed_vert_gain\t" << desc.fixed_vert_gain << "\n";
    cerr << "bandwidth_limit\t" << desc.bandwidth_limit << "\n";
    cerr << "vertical_vernier\t" << desc.vertical_vernier << "\n";
    cerr << "acq_vert_offset\t" << desc.acq_vert_offset << "\n";
    cerr << "wave_source\t" << desc.wave_source << "\n";
    cerr << "\n\n";
}

