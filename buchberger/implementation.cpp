#include <Singular/libsingular.h>

#include "kredwrapper.hpp"
#include <interface/buchberger_interface.hpp>

#include <iostream>
#include <fstream>
#include <stdexcept>
#include <unistd.h>
#include <vector>
#include <boost/variant.hpp>
#include <chrono>
#include "config.hpp"
#include "singular_functions.hpp"
#include "singular_algorithms.hpp"
#include <polys/prCopy.h>
#include "sys/stat.h"
#include "sys/types.h"
//#include <fstream>
//#include <boost/archive/binary_iarchive.hpp>
//#include <boost/archive/binary_oarchive.hpp>

std::pair<int,void*> make_singular_data(long const& input, [[maybe_unused]] std::string const& ids, [[maybe_unused]] bool const& delete_file);
std::pair<int,void*> make_singular_data(GpiBigint const& input, [[maybe_unused]] std::string const& ids, [[maybe_unused]] bool const& delete_file);
std::pair<int,void*> make_singular_data(std::string const& input, std::string const& ids, bool const& delete_file);
std::pair<int,void*> make_singular_data(GpiVariant const& input, std::string const& ids, bool const& delete_file);

class return_singular_data : public boost::static_visitor<std::pair<int,void*>>
{
private:
  std::string ids;
  bool delete_file;
public:
  return_singular_data(std::string const& ids, bool const& delete_file)
  {
    this->ids = ids;
    this->delete_file = delete_file;
  }

  std::pair<int,void*> operator() (const bool& data) const
  {
    return make_singular_data((long) data, this->ids, this->delete_file);
  }
  std::pair<int,void*> operator() (const int& data) const
  {
    return make_singular_data((long) data, this->ids, this->delete_file);
  }
  std::pair<int,void*> operator() (const long& data) const
  {
    return make_singular_data(data, this->ids, this->delete_file);
  }
  std::pair<int,void*> operator() (const unsigned int& data) const
  {
    return make_singular_data((long) data, this->ids, this->delete_file);
  }
  std::pair<int,void*> operator() (const long unsigned int& data) const
  {
    return make_singular_data((long) data, this->ids, this->delete_file);
  }
  std::pair<int,void*> operator() (const GpiBigint& data) const
  {
    return make_singular_data(data, this->ids, this->delete_file);
  }
  std::pair<int,void*> operator() (const std::string& data) const
  {
    return make_singular_data(data, this->ids, this->delete_file);
  }
  std::pair<int,void*> operator() (const GpiList& data) const
  {
    lists L=(lists)omAllocBin(slists_bin);
    L->Init(data.size());
    std::pair<int,void*> content;
    int i=0;
    for (GpiVariant const& elem : data) {
      content = make_singular_data(elem, this->ids, this->delete_file); // recursion! (elem will be of type GpiVariant)
      L->m[i].rtyp = content.first;
      L->m[i].data = content.second;
      i++;
    }
    return std::make_pair(LIST_CMD, L);
  }

  template <typename U>
  std::pair<int,void*> operator() (const U&) const
  {
    throw std::runtime_error ("Type not implemented!");
    return std::pair<int,void*>{};
  }
};

std::pair<int,void*> make_singular_data(long const& input, [[maybe_unused]] std::string const& ids, [[maybe_unused]] bool const& delete_file)
{
  //std::cout<<"make_singular_data long"<<std::endl;
  return std::make_pair(INT_CMD, (void*) (char*) (input));
}
std::pair<int,void*> make_singular_data(GpiBigint const& input, [[maybe_unused]] std::string const& ids, [[maybe_unused]] bool const& delete_file)
{
  //std::cout<<"make_singular_data bigint"<<std::endl;
  return std::make_pair(BIGINT_CMD, GpiBigint_to_singular_bigint(input)); //BIGINT
}
std::pair<int,void*> make_singular_data(std::string const& input, std::string const& ids, bool const& delete_file)
{
  //std::cout<<"make_singular_data string"<<std::endl;
  if(input.front()=='/' && input.back()!='/') // assume, that str_input = (path +) name of ssi-file storing the Singular object
    {return deserialize(input, ids, delete_file);}
  else                                        // pass the string directly to SINGULAR
    {return std::make_pair(STRING_CMD, (void *)omStrDup(input.c_str()));}
}
std::pair<int,void*> make_singular_data(GpiVariant const& input, std::string const& ids, bool const& delete_file)
{
  return boost::apply_visitor(return_singular_data(ids,delete_file), input);
}
std::pair<int,void*> make_singular_data(GpiList const& input, std::string const& ids, bool const& delete_file)
{
  //std::cout<<"make_singular_data list"<<std::endl;
  lists L=(lists)omAllocBin(slists_bin);
	L->Init(input.size());
  std::pair<int,void*> content;
  int i=0;
  for (GpiVariant const& elem : input) {
    content = make_singular_data(elem, ids, delete_file); // recursion! (elem will be of type GpiVariant)
    L->m[i].rtyp = content.first;
  	L->m[i].data = content.second;
    i++;
  }
  //std::cout<<"make_singular_data list DONE"<<std::endl;
  return std::make_pair(LIST_CMD, L);
}
std::pair<int,void*> make_singular_data(boost::variant<long, std::string, GpiList, GpiBigint> const& input, std::string const& ids, bool const& delete_file)
{
  switch(input.which()) {
    case 0: return make_singular_data( (boost::get<long>        (input)), ids, delete_file);
    case 1: return make_singular_data( (boost::get<std::string> (input)), ids, delete_file);
    case 2: return make_singular_data( (boost::get<GpiList>     (input)), ids, delete_file);
    case 3: return make_singular_data( (boost::get<GpiBigint>   (input)), ids, delete_file);
  }
	throw std::runtime_error ("Type not implemented!");
}
std::pair<int,void*> make_singular_data(boost::variant<long*, std::string*, GpiList*, GpiBigint*> const& input, std::string const& ids, bool const& delete_file)
{
  switch(input.which()) {
    case 0: return make_singular_data( *(boost::get<long*>        (input)), ids, delete_file);
    case 1: return make_singular_data( *(boost::get<std::string*> (input)), ids, delete_file);
    case 2: return make_singular_data( *(boost::get<GpiList*>     (input)), ids, delete_file);
    case 3: return make_singular_data( *(boost::get<GpiBigint*>   (input)), ids, delete_file);
  }
	throw std::runtime_error ("Type not implemented!");
}

bool write_singular_output(std::pair<int, void*> const& res, long& out_var)
{
  //std::cout<<"write_singular_output long"<<std::endl;
	if(res.first != INT_CMD) {return true;}
	out_var = (long) res.second;
	return false;
}
bool write_singular_output(std::pair<int, void*> const& res, GpiBigint& out_var) 
{
  //std::cout<<"write_singular_output bigint"<<std::endl;
	if(res.first != BIGINT_CMD) {return true;}
	//out_var = (GpiBigint) 404; //test
	out_var = singular_bigint_to_GpiBigint((number) res.second); //BIGINT
	return false;
}
bool write_singular_output(std::pair<int, void*> const& res, std::string& out_var, std::string const& base_filename, std::string const& singular_function_name)
{
  //std::cout<<"write_singular_output string"<<std::endl;
	if(res.first == get_struct_cmd()) { // return a string that is the (path +) name of an ssi-file containing the Singular object
		out_var = serialize((lists) res.second, base_filename, singular_function_name);
		return false;
	}
	else { if(res.first == STRING_CMD) { // return the string directly
		out_var = reinterpret_cast<char*> (res.second);
		return false;
	}}
	return true;
}
bool write_singular_output(std::pair<int, void*> const& res, GpiList& out_var, std::string const& base_filename, std::string const& singular_function_name)
{
  //std::cout<<"write_singular_output list"<<std::endl;
  out_var = {};
	if(res.first != LIST_CMD) {return true;}
	bool err=false;
	lists res_list = (lists) res.second;
	int n_results = lSize(res_list) + 1; // lSize gives the length of the list minus 1 !
	std::pair<int, void*> elem_data;
	for(int i=0; i<n_results && err==false; i++) {
		elem_data = std::make_pair(res_list->m[i].Typ(), res_list->m[i].Data());
		if(elem_data.first==INT_CMD) {
			long elem;
			err = write_singular_output(elem_data, elem);
			out_var.emplace_back(elem);
		}
		else { if(elem_data.first==STRING_CMD || elem_data.first==get_struct_cmd()) {
			std::string elem;
			err = write_singular_output(elem_data, elem, base_filename, singular_function_name);
			out_var.emplace_back(elem);
		}
		else { if(elem_data.first==LIST_CMD) {
			GpiList elem;
			err = write_singular_output(elem_data, elem, base_filename, singular_function_name);
			out_var.emplace_back(elem);
		}
		else {
			err = true;
		}}}
	}
  //std::cout<<"write_singular_output list DONE"<<std::endl;
	return err;
}
bool write_singular_output(std::pair<int, void*> const& res, boost::variant<long*,std::string*,GpiList*,GpiBigint*> out_ptr, std::string const& base_filename, std::string const& singular_function_name)
{
	switch(out_ptr.which()) {
		case 0: return write_singular_output(res, *boost::get<long*>        (out_ptr));
		case 1: return write_singular_output(res, *boost::get<std::string*> (out_ptr), base_filename, singular_function_name);
		case 2: return write_singular_output(res, *boost::get<GpiList*>     (out_ptr), base_filename, singular_function_name);
		case 3: return write_singular_output(res, *boost::get<GpiBigint*>   (out_ptr));
	}
	return true;
}





NO_NAME_MANGLING
void singular_buchberger_compute(std::string const& singular_library_name,
																 std::string const& singular_function_name,
															 	 std::string const& base_filename,
																 std::vector<boost::variant<long,std::string,GpiList,GpiBigint>> const& args_read,
																 std::vector<boost::variant<long,std::string,GpiList,GpiBigint>> const& args_in,
																 std::vector<boost::variant<long*,std::string*,GpiList*,GpiBigint*>> &args_inout,
																 std::vector<boost::variant<long*,std::string*,GpiList*,GpiBigint*>> &out,
																 std::vector<GpiList*> &out_many,
                                 bitset const& singular_options,
															 	 bool delete_files,
                                 bool silent)
{
	std::pair<int,lists> input;
	std::vector<std::pair<int, void*>> output;
	std::string ids = worker();
	int n_read     = args_read.size();
	int n_in       = args_in.size();
	int n_inout    = args_inout.size();
	int n_out      = out.size();
	int n_out_many = out_many.size();

	// start Singular and load the specified library:
	if(!silent) {std::cout << ids << " in Singular proc " << singular_function_name << std::endl;}
	init_singular (config::singularLibrary().string(),singular_options);
	load_singular_library(singular_library_name);

	// build input argument list:
	ScopedLeftv args;
	int i;
	for(i=0; i<n_read; i++) {
		args.add_argument(make_singular_data(args_read[i], ids, false)); // never delete files from read-only inputs!
	}
	for(i=0; i<n_in; i++) {
		args.add_argument(make_singular_data(args_in[i], ids, delete_files));
	}
	for(i=0; i<n_inout; i++) {
		args.add_argument(make_singular_data(args_inout[i], ids, delete_files));
	}

	// call the SINGULAR procedure:
	output = call_user_proc(singular_function_name, singular_library_name, args);

	// process the output:
	int token_cmd = get_struct_cmd();
	int output_size = output.size();
	if(output_size==1 && output[0].first!=INT_CMD && output[0].first!=token_cmd) // behaviour for a SINGULAR proc with no return ...
		{output_size = 0;}
	if(output_size != n_out + n_out_many + n_inout)
		{throw std::runtime_error (ids + ": wrong number of output pointers given to SINGULAR procedure " + singular_function_name
	                             + ", procedure returns " + std::to_string(output_size) + " arguments, but "

															 + std::to_string(n_out + n_out_many + n_inout) + " pointers given!"); }
	bool err;
	int j=0;
	for(i=0; i<n_inout; i++) {
		err = write_singular_output(output[j], args_inout[i], base_filename, singular_function_name); j++;
		if(err) { throw std::runtime_error (ids + ": wrong 'inout' output pointer given for the " + std::to_string(j) + "-th output of " + singular_function_name); }
	}
	for(i=0; i<n_out; i++) {
		err = write_singular_output(output[j], out[i], base_filename, singular_function_name); j++;
		if(err) { throw std::runtime_error (ids + ": wrong 'out' output pointer given for the " + std::to_string(j) + "-th output of " + singular_function_name); }
	}
	for(i=0; i<n_out_many; i++) {
		err = write_singular_output(output[j], out_many[i], base_filename, singular_function_name); j++;
		if(err) { throw std::runtime_error (ids + ": wrong 'out-many' output pointer given for the " + std::to_string(j) + "-th output of " + singular_function_name); }
	}
}


NO_NAME_MANGLING
void singular_init(std::string const& base_filename,
                   std::string const& input,
                   bool prev_queue_had_started,
                   GpiList& ecarts_GB,
                   std::vector<std::vector<std::vector<int> > >* Mvec,
                   long* nworkers,
                   GpiList* degBounds,
                   long* target_time,
                   long* max_batch_size,
                   double* head_size_factor,
                   bitset* singular_options,
                   bitset* bba_options,
                   GpiList* queue_lead_data,
                   int* prev_r,
                   long* syz_comp,
                   long* red_syz,
                   long* measure_timings,
                   int* rank,
#ifdef DEBUGFILE_BBA
                   std::string* first_elem,
#endif
                   GpiMap* runtime)
{
  std::string ids = worker();
  init_singular (config::singularLibrary().string(),*singular_options);


  double start_time,stop_time;
  start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  long force_continue;

  // read ideal from input
  GpiList si_opt;
  std::pair<int,void*> input_token = deserialize(input, ids, true);
  lists inputList = (lists) (((lists) input_token.second)->m[3]).data;
  int input_type = inputList->m[0].Typ();
  if (input_type!=IDEAL_CMD && input_type!=MODUL_CMD) {
      throw std::runtime_error (ids + ": invalid input type, expected ideal or module!");
  }
  ideal F = (ideal) inputList->m[0].data;
  // read nworkers
  if( write_singular_output(std::make_pair((inputList->m[1]).Typ(), static_cast<void*> ((inputList->m[1]).Data())), nworkers, base_filename, "init") )
  { throw std::runtime_error (ids + ": error reading nworkers in init!"); }
  // read degree bound(s)
  if( write_singular_output(std::make_pair((inputList->m[2]).Typ(), static_cast<void*> ((inputList->m[2]).Data())), degBounds, base_filename, "init") )
    { throw std::runtime_error (ids + ": error reading degree bounds list in init!"); }
  // read force_continue
  if( write_singular_output(std::make_pair((inputList->m[3]).Typ(), static_cast<void*> ((inputList->m[3]).Data())), &force_continue, base_filename, "init") )
  { throw std::runtime_error (ids + ": error reading force_continue in init!"); }
  // read target_time
  if( write_singular_output(std::make_pair((inputList->m[4]).Typ(), static_cast<void*> ((inputList->m[4]).Data())), target_time, base_filename, "init") )
    { throw std::runtime_error (ids + ": error reading target_time in init!"); }
  // read max_batch_size
  if( write_singular_output(std::make_pair((inputList->m[5]).Typ(), static_cast<void*> ((inputList->m[5]).Data())), max_batch_size, base_filename, "init") )
    { throw std::runtime_error (ids + ": error reading max_batch_size in init!"); }
  // read head_size_factor
  long head_size_factor_long;
  if( write_singular_output(std::make_pair((inputList->m[6]).Typ(), static_cast<void*> ((inputList->m[6]).Data())), &head_size_factor_long, base_filename, "init") )
    { throw std::runtime_error (ids + ": error reading head_size_factor in init!"); }
  (*head_size_factor) = static_cast<double>(head_size_factor_long)/100.0;
  if( write_singular_output(std::make_pair((inputList->m[7]).Typ(), static_cast<void*> ((inputList->m[7]).Data())), syz_comp, base_filename, "init") )
    { throw std::runtime_error (ids + ": error reading syz_comp in init!"); }
  if( write_singular_output(std::make_pair((inputList->m[8]).Typ(), static_cast<void*> ((inputList->m[8]).Data())), red_syz, base_filename, "init") )
    { throw std::runtime_error (ids + ": error reading red_syz in init!"); }
    if( write_singular_output(std::make_pair((inputList->m[9]).Typ(), static_cast<void*> ((inputList->m[9]).Data())), si_opt, base_filename, "init") )
    { throw std::runtime_error (ids + ": error reading singular options in init!"); }
  if( write_singular_output(std::make_pair((inputList->m[10]).Typ(), static_cast<void*> ((inputList->m[10]).Data())), measure_timings, base_filename, "init") )
    { throw std::runtime_error (ids + ": error reading measure_timings in init!"); }

  (*singular_options) = long2bitset(boost::get<long>(si_opt.front()), boost::get<long>(si_opt.back()));
  set_global_singular_options(*singular_options, &si_opt_1, &si_opt_2);

  if(*red_syz<0)
    *red_syz=0;
  if(*red_syz>2)
    *red_syz=2;
  if(*syz_comp<0)
    *syz_comp=0;

  if(*syz_comp>0) {
    //k=si_max(id_RankFreeModule(mod,currRing),id_RankFreeModule(submod,currRing));
    //k=si_max(k,(int)mod->rank);

    ring orig_ring=currRing;
    writeRingSSI(orig_ring, base_filename + "basering");

    ring syz_ring=rAssure_SyzOrder(orig_ring,TRUE);
    rSetSyzComp(*syz_comp,syz_ring);

    if (orig_ring != syz_ring) {
      rChangeCurrRing(syz_ring);
      ideal F_tmp = F;
      //F = idrCopyR_NoSort(F,orig_ring,syz_ring);
      F = idrCopyR(F,orig_ring,syz_ring);
      id_Delete(&F_tmp, orig_ring);
      rDelete(orig_ring);
    }

    


/*
    if (singular_options.is_element(RETURN_SB) || *red_syz) {
      *syz_comp *= -1;
      // Deactivate syzComp so the computation will be done in the changed ring,
      // but syzygies will be treated like normal GB elements. Thus these syzygy
      // elements will be a GB of the syzygy module and the other elements form
      // a GB of the input ideal/module.
      // Same if only red_syz is set (though then the syzygies will ONLY be
      // used as reducers, so the syzygies will be interreduced but no GB).
    }
*/
  }

  // bba_options:
  if (input_type==IDEAL_CMD) {
    if(idHomIdeal(F, currRing->qideal)) {
      bba_options->ins(HOMOG);
      std::cout << "HOMOG" << std::endl;
    }
    else std::cout << "!HOMOG" << std::endl;
  }
  else { // i.e. MODUL_CMD
    intvec * w = nullptr;
    if(idHomModule(F, currRing->qideal, &w)) {
      bba_options->ins(HOMOG);
      std::cout << "HOMOG" << std::endl;
    }
    else std::cout << "!HOMOG" << std::endl;
    if (w != nullptr) {
      delete w;
    }
  }
  if ((!bba_options->is_element(HOMOG) || singular_options->is_element(SUGARCRIT) || singular_options->is_element(WEIGHTM)) && !singular_options->is_element(NOT_SUGAR)) {
    bba_options->ins(HONEY);
    std::cout << "HONEY" << std::endl;
  }
  else std::cout << "!HONEY" << std::endl;
  if (currRing->pLexOrder) {
    bba_options->ins(LEX);
    std::cout << "LEX" << std::endl;
  }
  else std::cout << "!LEX" << std::endl;
  if (singular_options->is_element(SUGARCRIT) || bba_options->is_element(HOMOG)) {
    bba_options->ins(GEBAUER);
    std::cout << "GEBAUER" << std::endl;
  }
  else std::cout << "!GEBAUER" << std::endl;
  
  

  if(*syz_comp>0) {*rank = (int) *syz_comp;}
  else            {*rank = (int) F->nrows;}


  // SINGULAR options (result of 'option(get);')
  //si_opt->first  = si_opt_1;
  //si_opt->second = si_opt_2;

  // check if a previous computation with the same inout used the same directory and, if so, continue from there, else abort.
  // see if there is a checksum file, if so compare to input:
  std::hash<std::string> string_hash_fct;
  std::string degBounds_string = (std::string) lString((lists) ((inputList->m[2]).data), true, 1);
  size_t degBounds_checksum = string_hash_fct (degBounds_string);
  //long degBounds_checksum_long = static_cast<long int>(degBounds_checksum % static_cast<size_t>(LONG_MAX));

  std::string poly_str="";
  for(int i=0; i<F->ncols; i++)
  {
    std::string poly_string = std::to_string(i) + ": " + ((std::string) p_String(F->m[i], currRing, currRing));
    poly_str = poly_str + "," + std::to_string(string_hash_fct (poly_string));
  }
  leftv cur_ring = (leftv) omAlloc0Bin(sleftv_bin); cur_ring->rtyp=LIST_CMD; cur_ring->data=currRing;
  leftv res      = (leftv) omAlloc0Bin(sleftv_bin); res->rtyp=LIST_CMD;
  jjRINGLIST(res,cur_ring);
  lists rlist = (lists) res->data;
  std::string rlist_str     = (std::string) lString(rlist, true, 1);
  omFreeBin (cur_ring, sleftv_bin);
  omFreeBin (res, sleftv_bin);
  std::size_t poly_checksum = string_hash_fct (poly_str + rlist_str);
  //long poly_checksum_long = static_cast<long int>(poly_checksum % static_cast<size_t>(LONG_MAX));

  #ifdef DEBUG_BBA
  std::cout << "checksum poly     : " << poly_checksum      << std::endl;
  std::cout << "checksum degBounds: " << degBounds_checksum << std::endl;
  std::cout << "force_continue    : " << force_continue     << std::endl;
  #endif


  if (force_continue==2) // overwrite files from previous computation(s)
  {
    int nfiles=0;
    // delete everything and continue as if gspc_buchberger is called for the first time
    std::remove((base_filename+"checksum").c_str());
    std::remove((base_filename+"LOG.txt").c_str());
    for (int i=1; ; i++)
    {
      std::ifstream fFileIn(base_filename+"intermediate_files/f"+std::to_string(i));
      if (fFileIn.good())
      {
        std::remove((base_filename+"intermediate_files/f"+std::to_string(i)).c_str());
      }
      else
      {
        std::remove((base_filename+"intermediate_files/f"+std::to_string(i)+"_incomplete").c_str());
        nfiles = i;
        break;
      }
    }
    for (int i=1; i<=nfiles; i++)
    {
      std::remove((base_filename+"result/g"+std::to_string(i)).c_str());
      std::remove((base_filename+"result/g"+std::to_string(i)+"_incomplete").c_str());
      for(int j=i+1; j<=nfiles; j++)
      {
        std::remove((base_filename+"queue/started/"          +std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"queue/zero_reduction/"   +std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"queue/new_element/"      +std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"queue/chain_criterion/"  +std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"queue/product_criterion/"+std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"queue/cancelled_s_pair/" +std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"queue/cancelled_element/"+std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"queue/degree_bound/"     +std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"temporary_files/intermediate_result_"+std::to_string(i)+"_"+std::to_string(j)).c_str());
        std::remove((base_filename+"temporary_files/intermediate_result_"+std::to_string(i)+"_"+std::to_string(j)+"_incomplete").c_str());
      }
    }
    (*prev_r)=0;
  }
  else
  {
    for (int i=1; ; i++)
    {
      std::ifstream fFileIn(base_filename+"intermediate_files/f"+std::to_string(i));
      if (!fFileIn.good())
      {
        (*prev_r) = i-1;
        break;
      }
    }
  }

  // compare to previous input using a checksum and throw error if they do not agree
  std::ifstream csFileIn(base_filename+"checksum");
  if (csFileIn.good() && force_continue!=2) // file exists
  {
    std::string oldLine1, oldLine2;
    std::getline(csFileIn, oldLine1);
    std::getline(csFileIn, oldLine2);
    csFileIn.close();

    if (oldLine1!=std::to_string(poly_checksum))
    {
      if(prev_queue_had_started) {std::remove((base_filename+"queue/NOT_STARTED").c_str());}
      throw std::runtime_error (ids + ": Directory contains files from a previous computation with different input ideal!");
    }
    if (oldLine2!=std::to_string(degBounds_checksum))
    {
      if (force_continue==1) // continue even with different degree bound
        {
          std::ofstream csFile(base_filename+"checksum",std::ios::trunc);
          csFile << poly_checksum << '\n';
          csFile << degBounds_checksum;
          csFile.close();
        }
      else
        {
          if(prev_queue_had_started) {std::remove((base_filename+"queue/NOT_STARTED").c_str());}
          throw std::runtime_error (ids + ": Directory contains files from a previous computation with different degree bound(s)!");
        }
    }
  }
  else
  {
    csFileIn.close();
    std::ofstream csFile(base_filename+"checksum",std::ios::trunc);
    csFile << poly_checksum << '\n';
    csFile << degBounds_checksum;
    csFile.close();
  }

  if (force_continue!=2) // remove incomplete files from previous computation(s)
  {
    int nfiles = (*prev_r) + 1;
    for (int i=1; i<=nfiles; i++)
    {
      std::remove((base_filename+"result/g"+std::to_string(i)+"_incomplete").c_str());
      for(int j=i+1; j<=nfiles; j++)
      {
        std::remove((base_filename+"temporary_files/intermediate_result_"+std::to_string(i)+"_"+std::to_string(j)+"_incomplete").c_str());
      }
    }
  }

  // From now on we can assume, that the files f1,f2,..., f{prev_r} exist from a previous computation.

  if (!prev_queue_had_started || (*prev_r)==0)
  {
    if (singular_options->is_element(INTSTRATEGY)) {
      for(int i=0; i<F->ncols; i++)
      {
        //F->m[i] = p_Cleardenom(F->m[i], currRing);
        number c;
        p_Cleardenom_n(F->m[i], currRing, c);
        n_Delete(&c, currRing->cf);
      }
    }
    else
    {
      for(int i=0; i<F->ncols; i++)
      {
        p_Norm(F->m[i], currRing);
      }
    }
  }

  stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  if ((*measure_timings)!=0) {
    (*runtime)[(std::string) "reading input ideal in init"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
  }

  start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  ideal F_sorted = idInit(IDELEMS(F),F->rank);
  if ((*prev_r)>0 && prev_queue_had_started) // read in from files f1,f2,... (BROKEN)
  {
    //QQ 
    ideal FF = idInit(1,1);
    
    idInsertPolyOnPos(FF,readPolySSI(base_filename+"intermediate_files/f1",false),0); // insert first polynomial of F

    for(int i=1; i<(*prev_r); i++)
    {
      FF->rank = id_RankFreeModule(FF, currRing, currRing);
      if (FF->rank==0) {FF->rank=1;}

      // take next polynomial...
      poly new_f = readPolySSI(base_filename+"intermediate_files/f"+std::to_string(i+1),false);

      idInsertPolyOnPos(FF,new_f,i);
      id_Delete(&FF, currRing);
    }
  }
  else // build f1,f2,... from input ideal
  {
    intvec *sort   = idSort(F);
    for (int i=0; i<sort->length();++i)
      {F_sorted->m[i] = F->m[(*sort)[i]-1];} //!!
      //{F_sorted->m[i] = F->m[i];}
    delete sort;

    //QQ idInsertPolyOnPos(FF,p_Copy(F_sorted->m[0], currRing),0); // insert first polynomial of F
    poly f1 = F_sorted->m[0];
    writePolySSI(f1, base_filename+"intermediate_files/f1");

    int l = 0;
    int const ecart = (int) (p_LDeg(f1,&l,currRing)-p_FDeg(f1,currRing));
    ecarts_GB.push_back(ecart);
    write_generator_ecart(base_filename, 1, ecart);

    int ind=2;
    for(int i=1; i<F->ncols; i++)
    {
      // take next polynomial...
      poly new_f = F_sorted->m[i];
      
      /*
      FF->rank = id_RankFreeModule(FF, currRing, currRing);
      if (FF->rank==0) {FF->rank=1;}
      
      //new_f = kNF(FF, currRing->qideal, new_f, 0, 4); //WHY JUST WHY ???
      //std::cout << "intstrat + redtail: " << (singular_options.is_element(INTSTRATEGY) ? 4 : 0)+(singular_options.is_element(REDTAIL) ? 0 : 1) << ", red_syz: " << *red_syz << ", syz_comp: " << *syz_comp << std::endl;
      new_f = kNF(FF, currRing->qideal, new_f, *red_syz==0 ? *syz_comp : 0, (singular_options.is_element(INTSTRATEGY) ? 4 : 0)+(singular_options.is_element(REDTAIL) ? 0 : 1));
      */

      if(new_f!=NULL) // if the new polynomial is not zero, insert it into FF and write it to file
      {
        if (singular_options->is_element(INTSTRATEGY)) {
          //FF->m[i] = p_Cleardenom(FF->m[i], currRing);
          number c;
          p_Cleardenom_n(new_f, currRing, c);
          n_Delete(&c, currRing->cf);
        }
        else
        {
          p_Norm(new_f, currRing);
        }

        //std::cout << i << "-th POLYNOMIAL: "<< p_String(new_f, currRing, currRing) << std::endl;

        int length_1 = 0;
        int degree_1 = currRing->pLDeg(new_f, &length_1, currRing);
        GpiList lead_1 = {};
        for (int j=1; j<=currRing->N; j++)
        {
          lead_1.emplace_back((int) p_GetExp(new_f, j, currRing));
        }
        lead_1.emplace_back((int) p_GetComp(new_f, currRing)); // last entry = component

        writePolySSI(new_f, base_filename+"temporary_files/intermediate_result_"+std::to_string(ind)+"_"+std::to_string(ind));
        queue_lead_data->emplace_back(GpiList({degree_1, length_1, lead_1, lead_1}));
        //idInsertPolyOnPos(FF,new_f,ind);
        ind++;
      }
    }  
    
  }


/*
  if (singular_options.is_element(INTSTRATEGY)) {
    for(int i=0; i<FF->ncols; i++)
    {
      //FF->m[i] = p_Cleardenom(FF->m[i], currRing);
      number c;
      p_Cleardenom_n(FF->m[i], currRing, c);
      n_Delete(&c, currRing->cf);
    }
  }
  else
  {
    for(int i=0; i<FF->ncols; i++)
    {
      p_Norm(FF->m[i], currRing);
    }
  }
*/

  //building Mvec
  //std::vector<std::vector<int>> Mvec;
  //std::cout<<"-----> 4 <-----"<<std::endl;

  //QQ for (int i=0; i<FF->ncols; i++)
  //QQ {


    std::vector<int> Mjvec;
    std::vector<int> Mjvec2;
    std::vector<int> Mjvec_extra;

    //std::cout<<"-----> 5 <-----"<<std::endl;
    
    //QQpoly first  = FF->m[i];     // first term
    poly first  = F_sorted->m[0];     // first term
    
    #ifdef DEBUGFILE_BBA
    char* raw = p_String(first, currRing, currRing);
    (*first_elem) = (std::string) raw;
    omFree(raw);
    #endif

    //while (p_GetComp(first, currRing) > *syz_comp)
    //  pIter(first);

    for (int j=1; j<=currRing->N; j++)
    {
      Mjvec.emplace_back(p_GetExp(first, j, currRing));
    }
    Mjvec.emplace_back(p_GetComp(first, currRing)); // last entry = component


    //std::cout<<"-----> 6 <-----"<<std::endl;
    poly second = first->next;  // second term
    //std::cout<<"-----> 6.1 <-----"<<std::endl;
    //while (second!=NULL && p_GetComp(second, currRing) > *syz_comp) {
    //  //std::cout<<"-----> 6.2 <-----"<<std::endl;
    //  pIter(second);
    //}
    //std::cout<<"-----> 7 <-----"<<std::endl;
    if(second==NULL || (*red_syz<2 && isSyzygy(second, *syz_comp))) {
      for (int j=1; j<=currRing->N; j++)
        {Mjvec2.emplace_back(0);}
      Mjvec2.emplace_back(-1); // last entry = component
    }
    else  {
      for (int j=1; j<=currRing->N; j++)
        {Mjvec2.emplace_back(p_GetExp(second, j, currRing));}
      Mjvec2.emplace_back(p_GetComp(second, currRing)); // last entry = component
    }
    //std::cout<<"-----> 8 <-----"<<std::endl;

    int len=0;
    Mjvec_extra.emplace_back((int) currRing->pLDeg(first, &len, currRing)); // degree     
    Mjvec_extra.emplace_back((int) len);                                    // length
    //Mjvec_extra.emplace_back(...);                                        // ...
    //...
    std::vector<std::vector<int>> Mjvec_entry = {Mjvec, Mjvec2, Mjvec_extra};
    (*Mvec).emplace_back(Mjvec_entry);
  //QQ }

  //std::cout<<"-----> 9 <-----"<<std::endl;

  id_Delete(&F, currRing);

  //id_Delete(&F_sorted, currRing);
  long elems = (long) F_sorted->nrows * (long) F_sorted->ncols;
  if (elems>0) {omFreeSize((ADDRESS) (F_sorted->m),sizeof(poly)*elems);}
  omFreeBin((ADDRESS) F_sorted, sip_sideal_bin);

  //QQ id_Delete(&FF, currRing);

  omUpdateInfo();
  long max_mem = om_Info.MaxBytesSystem / 1024;
  if ((*measure_timings)!=0) {
    (*runtime)[(std::string) "memory used in NF_of_spoly"] = GpiList({-1.0, -1.0, -1.0, max_mem});
    double current_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    (*runtime)[ids] = GpiList({-1.0, -1.0, current_time, max_mem});
  }

  stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  if ((*measure_timings)!=0) {
    (*runtime)[(std::string) "saving initial ideal elements in init"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
  }



}


NO_NAME_MANGLING
void singular_buchberger_compute_NF(std::string const& base_filename,
                                    int r,
                                    int index_i,
                                    int index_j,
                                    int old_r,
                                    int syzygy,
                                    long syz_comp,
                                    long red_syz,
                                    bitset const& singular_options,
                                    bitset const& bba_options,
                                    [[maybe_unused]] int spoly_ecart,
                                    int deg_l_spoly,
                                    long measure_timings,
                                    GpiMap* runtime,
                                    GpiList* NF)
{

	std::string ids = worker();
  std::string save_filename = base_filename+"temporary_files/intermediate_result_"+std::to_string(index_i)+"_"+std::to_string(index_j);
  [[maybe_unused]] int status=42;


	//// start Singular ////
	init_singular (config::singularLibrary().string(),singular_options);
  double start_time,stop_time;


  //// extend the worker-local Singular reduction strategy ////
  start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  static singular_buchberger::kNFReducerStrategy* reducer_strategy = NULL;
  if (reducer_strategy == NULL)
  {
    int const first_ecart = read_generator_ecart(base_filename, 1);
    poly const first_generator = read_generator(base_filename, 1, singular_options);
    reducer_strategy = singular_buchberger::kNFReducerStrategyCreate(
      bba_options.is_element(HOMOG), bba_options.is_element(HONEY));
    if (reducer_strategy == NULL)
      throw std::runtime_error("could not initialize Singular reducer strategy");
    if (!singular_buchberger::kNFReducerStrategyAdd(
          reducer_strategy, first_generator, first_ecart))
      throw std::runtime_error("could not add first generator to Singular reducer strategy");
  }
  for (int k = singular_buchberger::kNFReducerStrategySize(reducer_strategy) + 1;
       k <= r; k++)
  {
    int const ecart = read_generator_ecart(base_filename, k);
    poly const generator = read_generator(base_filename, k, singular_options);
    if (!singular_buchberger::kNFReducerStrategyAdd(
          reducer_strategy, generator, ecart))
      throw std::runtime_error("could not add generator to Singular reducer strategy");
  }
  stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  if (measure_timings != 0) {
    // Keep the established report key; this now also includes inserting newly
    // read generators into the persistent Singular strategy.
    (*runtime)[(std::string) "reading generators in NF_of_spoly (static)"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
  }

  //// compute NF(spoly(F[i],F[j]), F) ////
  poly NF_spoly;
  if (old_r == 0) // new reduction
  {
    poly const generator_i = singular_buchberger::kNFReducerStrategyGenerator(
      reducer_strategy, index_i-1);
    poly const generator_j = singular_buchberger::kNFReducerStrategyGenerator(
      reducer_strategy, index_j-1);
    if (generator_i == NULL || generator_j == NULL)
      throw std::runtime_error(
        "generator index missing from Singular reducer strategy: i="
        + std::to_string(index_i) + ", j=" + std::to_string(index_j)
        + ", r=" + std::to_string(r) + ", size="
        + std::to_string(singular_buchberger::kNFReducerStrategySize(
            reducer_strategy)));
    poly spoly;
    LObject Pair;
    //std::cout<<"----- NF_spoly -----> 1 <-----"<<std::endl;
    //if(TEST_syz_comp_ARG==0) {
    Pair.Init();
    Pair.p1=generator_i;
    Pair.p2=generator_j;
    start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    if (syzygy<2) { // 0: spair of GB elements, 1: spair of syzygies, 2: product criterion pair
      ksCreateSpoly(&Pair);
      spoly = Pair.p;
      /*
      }
      else
      {
        // get lead exponents
        GpiList::const_iterator itM = std::next(M.begin(), index_i-1);
        std::vector<int> m1 = list2vec(get_list(get_list(*itM).front()));
        itM = std::next(itM, index_j-index_i);
        std::vector<int> m2 = list2vec(get_list(get_list(*itM).front()));
        std::vector<int>::const_iterator it1 = m1.begin();
        std::vector<int>::const_iterator it2 = m2.begin();
        std::vector<int> a1,a2;
        int nvars = m1.size()-1;
        //std::cout<<"----- NF_spoly -----> 2 <-----"<<std::endl;
        for(int k=0; k<nvars; ++it1, ++it2, k++)
        {
          a1.emplace_back(std::max(0,*it2-*it1));
          a2.emplace_back(std::max(0,*it1-*it2));
        }
        poly p1 = p_Copy(generator_i, currRing);
        poly p2 = p_Copy(generator_j, currRing);
        //std::cout<<"----- NF_spoly -----> 3 <-----"<<std::endl;
        // so spoly = p1*a1 - p2*a2  (interpreting a1,a2 as monomials)
        poly p1_term=p1;
        poly p2_term=p2;
        for (; p1_term!=NULL; pIter(p1_term)) {
          for (int k=0; k<nvars; k++)
          p1_term->exp[k] += a1[k];
        }
        for (; p2_term!=NULL; pIter(p2_term)) {
          for (int k=0; k<nvars; k++)
          p2_term->exp[k] += a2[k];
        }
        //std::cout<<"----- NF_spoly -----> 4 <-----"<<std::endl;
        spoly = p_Add_q(p1, p_Neg(p2, currRing), currRing);
      }
      */
      //std::cout<<p_String(spoly, currRing, currRing)<<std::endl;
      //std::cout<<"----- NF_spoly -----> 5 <-----"<<std::endl;

      #ifdef DEBUG_BBA
      std::cout << "spoly("<<index_i<<","<<index_j<<"):" << std::endl;
      //std::cout << p_String(Pair.p, currRing, currRing) << std::endl;
      std::cout << p_String(spoly, currRing, currRing) << std::endl;
      #endif
      //if (singular_options.is_element(INTSTRATEGY)) {NF_spoly = kNF(F,currRing->qideal,Pair.p,syz_comp,4);}
      //else                      {NF_spoly = kNF(F,currRing->qideal,Pair.p,syz_comp);}
      //std::cout<<"----- NF_spoly -----> 6 <-----"<<std::endl;

      #ifdef OLD_REDTAIL
      //NF_spoly = kNF(F, currRing->qideal, spoly, 0, 4); //WHY JUST WHY ???
      //std::cout << "intstrat + redtail: " << (singular_options.is_element(INTSTRATEGY) ? 4 : 0)+(singular_options.is_element(REDTAIL) ? 0 : 1) << ", red_syz: " << red_syz << ", syz_comp: " << syz_comp << std::endl;
      NF_spoly = singular_buchberger::kNFWithReducer(spoly, reducer_strategy, spoly_ecart, red_syz==0 ? syz_comp : 0, singular_options.is_element(REDTAIL), &status);
      #else
      NF_spoly = singular_buchberger::kNFWithReducer(spoly, reducer_strategy, spoly_ecart, red_syz==0 ? syz_comp : 0, false, &status);
      #endif

      //std::cout<<"----- NF_spoly -----> 7 <-----"<<std::endl;

      #ifdef DEBUG_BBA
      std::cout << "NF(spoly("<<index_i<<","<<index_j<<"),G_"<<r<<"):" << std::endl;
      //std::cout << "RESULT OF NFSPOLY (may be the new " << r+1 << "-th element)" << std::endl;
      std::cout << p_String(NF_spoly, currRing, currRing) << std::endl;
      #endif
    }
    else { // directly construct spoly from product criterion
      // split into polynomial part and lift part:
      poly p1_poly=p_Copy(Pair.p1, currRing);
      poly p1_lift = p1_poly;
      poly p1_last = NULL;
      while (p1_lift!=NULL && p_GetComp(p1_lift, currRing)==1) {
        __p_GetComp(p1_lift,currRing) = 0; // turn rank 1 vector into polynomial
        p1_last = p1_lift;
        p1_lift = pNext(p1_lift);
      }
      if (p1_last!=NULL) {
        pNext(p1_last) = NULL; // split here
      }
      else {
        p1_poly = NULL;
      }

      poly p2_poly=p_Copy(Pair.p2, currRing);
      poly p2_lift = p2_poly;
      poly p2_last = NULL;
      while (p2_lift!=NULL && p_GetComp(p2_lift, currRing)==1) {
        __p_GetComp(p2_lift,currRing) = 0; // turn rank 1 vector into polynomial
        p2_last = p2_lift;
        p2_lift = pNext(p2_lift);
      }
      if (p2_last!=NULL) {
        pNext(p2_last) = NULL; // split here
      }
      else {
        p2_poly = NULL;
      }

      spoly = p_Sub( p_Mult_q(p1_poly, p2_lift, currRing), p_Mult_q(p2_poly, p1_lift, currRing), currRing);
      spoly_ecart = spoly_ecart + deg_l_spoly - p_FDeg(spoly, currRing);

      #ifdef OLD_REDTAIL
      //NF_spoly = kNF(F, currRing->qideal, spoly, 0, 4); 
      //std::cout << "intstrat + redtail: " << (singular_options.is_element(INTSTRATEGY) ? 4 : 0)+(singular_options.is_element(REDTAIL) ? 0 : 1) << ", red_syz: " << red_syz << ", syz_comp: " << syz_comp << std::endl;
      NF_spoly = singular_buchberger::kNFWithReducer(spoly, reducer_strategy, spoly_ecart, red_syz==0 ? syz_comp : 0, singular_options.is_element(REDTAIL), &status);
      #else
      NF_spoly = singular_buchberger::kNFWithReducer(spoly, reducer_strategy, spoly_ecart, red_syz==0 ? syz_comp : 0, false, &status);
      #endif

      /*
      if (singular_options.is_element(INTSTRATEGY))
      {
        //f = p_Cleardenom(f, currRing);
        number c;
        p_Cleardenom_n(NF_spoly, currRing, c);
        n_Delete(&c, currRing->cf);
      }
      else
      {
        p_Norm(NF_spoly, currRing);
      }
      */
    }

    //std::cout<<"----- NF_spoly -----> 8 <-----"<<std::endl;

    Pair.Delete();

    stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    if (measure_timings!=0) {
      (*runtime)[(std::string) "applying NF in NF_of_spoly"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
    }
  }
  else // continue a previous reduction (now with more reducers)    OR: initial generators! (old_r==-1)
  {
    //std::cout<<"----- re-reduction -----> 1 <-----"<<std::endl;
    start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    poly prev_result = readPolySSI(save_filename, true);
    stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    if (measure_timings!=0) {
      (*runtime)[(std::string) "reading partially reduced poly in NF_of_spoly"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
    }

    //std::cout<<"----- re-reduction -----> 2 <-----"<<std::endl;
    start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    //std::cout<<"----- re-reduction -----> 3 <-----"<<std::endl;
    
    spoly_ecart = spoly_ecart + deg_l_spoly - p_FDeg(prev_result, currRing);
    
    #ifdef OLD_REDTAIL
    //NF_spoly = kNF(F, currRing->qideal, prev_result, 0, 4); //WHY JUST WHY ???
    //std::cout << "intstrat + redtail: " << (singular_options.is_element(INTSTRATEGY) ? 4 : 0)+(singular_options.is_element(REDTAIL) ? 0 : 1) << ", red_syz: " << red_syz << ", syz_comp: " << syz_comp << std::endl;
    NF_spoly = singular_buchberger::kNFWithReducer(prev_result, reducer_strategy, spoly_ecart, red_syz==0 ? syz_comp : 0, singular_options.is_element(REDTAIL), &status);
    #else
    NF_spoly = singular_buchberger::kNFWithReducer(prev_result, reducer_strategy, spoly_ecart, red_syz==0 ? syz_comp : 0, false, &status);
    #endif

    //std::cout<<"----- re-reduction -----> 4 <-----"<<std::endl;

    //std::cout<<"----- re-reduction -----> 5 <-----"<<std::endl;

    p_Delete(&prev_result, currRing);
    //std::cout<<"----- re-reduction -----> 6-8 <-----"<<std::endl;

    stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    if (measure_timings!=0) {
      (*runtime)[(std::string) "applying NF in NF_of_spoly"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
    }
  }
  //std::cout<<"----- NF_spoly -----> 9 <-----"<<std::endl;


  // normalizing to lead coeff 1 or content 1 depending on option(intStrategy)
  if (NF_spoly!=NULL)
  {
    if (singular_options.is_element(INTSTRATEGY))
    {
      //f = p_Cleardenom(f, currRing);
      number c;
      p_Cleardenom_n(NF_spoly, currRing, c);
      n_Delete(&c, currRing->cf);
    }
    else
    {
      p_Norm(NF_spoly, currRing);
    }
  }


  //std::cout<<"----- NF_spoly -----> 10 <-----"<<std::endl;

  //// save result ////
  bool is_syz = red_syz==0 && isSyzygy(NF_spoly, syz_comp);
  //std::cout<<"----- NF_spoly -----> 10.01 <-----"<<std::endl;
  if (is_syz) // 0-reduction and non-trivial syzygy must be saved (if red_syz>0 this will be done in a later step)
  {
    //std::cout<<"----- NF_spoly -----> 10.02 <-----"<<std::endl;
    //writePolySSI(NF_spoly, save_filename);
    //std::cout<<"----- NF_spoly -----> 10.03 <-----"<<std::endl;

    ring syz_ring = currRing;
    ring orig_ring = readRingSSI(base_filename + "basering", false);
    //std::cout<<"----- NF_spoly -----> 10.04 <-----"<<std::endl;

    pSubtractComp(NF_spoly,syz_comp);

    //std::cout<<"----- NF_spoly -----> 10.05 <-----"<<std::endl;
    poly syzygy = NF_spoly;
    if(syz_ring!=orig_ring)
    {
      //std::cout<<"----- NF_spoly -----> 10.06 <-----"<<std::endl;
      rChangeCurrRing(orig_ring);
      syzygy = prMoveR(NF_spoly, syz_ring, orig_ring);
      //std::cout<<"----- NF_spoly -----> 10.07 <-----"<<std::endl;
      //rDelete(syz_ring);
    }
    //std::cout<<"----- NF_spoly -----> 10.08 <-----"<<std::endl;

    writePolySSI(syzygy, save_filename); // save the syzygy in the original basering
    //std::cout<<"----- NF_spoly -----> 10.09 <-----"<<std::endl;

    //change back to prevent errorsingular_options,
    if(syz_ring!=orig_ring) {
      //if (singular_options.is_element(REDSB))
      p_Delete(&syzygy, currRing);
      rChangeCurrRing(syz_ring);
      rDelete(orig_ring);
    }

  }
  //std::cout<<"----- NF_spoly -----> 10.1 <-----"<<std::endl;
  if (NF_spoly==NULL || is_syz) // 0-reduction
  {
    //std::cout<<"----- NF_spoly -----> 10.2 <-----"<<std::endl;
    GpiVariant result;
    poke("i",result, index_i);
    poke("j",result, index_j);
    poke("old_r",result, r);
    poke("lead_data", result, GpiList({}));
    NF->push_back(result);
    //std::cout<<"----- NF_spoly -----> 10.3 <-----"<<std::endl;
  }
  else // did NOT reduce to 0
  {
    //std::cout<<"----- NF_spoly -----> 10.4 <-----"<<std::endl;
    GpiList m;
    GpiList m2;
    GpiList m_extra;
    int n = currRing->N; // number of variables
    poly NF_spoly_lead = NF_spoly;
    //while (p_GetComp(NF_spoly_lead, currRing) > syz_comp)
    //  pIter(NF_spoly_lead);
    for(int k=1; k<=n; k++)
    {
      m.emplace_back((int) p_GetExp(NF_spoly_lead,k,currRing));
    }
    m.emplace_back((int) p_GetComp(NF_spoly_lead, currRing));

    //int is_syzygy = (int) (syz_comp<0 && p_GetComp(NF_spoly_lead, currRing)>-syz_comp); // element is actually a syzygy

    poly NF_spoly_second_lead = NF_spoly_lead->next;
    //while (NF_spoly_second_lead!=NULL && p_GetComp(NF_spoly_second_lead, currRing) > syz_comp)
    //  pIter(NF_spoly_second_lead);
    if(NF_spoly_second_lead==NULL || (red_syz<2 && isSyzygy(NF_spoly_second_lead,syz_comp))) {
      for(int k=1; k<=n; k++)
        {m2.emplace_back((int) 0);}
      m2.emplace_back((int) -1);
    }
    else {
      for(int k=1; k<=n; k++)
        {m2.emplace_back((int) p_GetExp(NF_spoly_second_lead,k,currRing));}
      m2.emplace_back((int) p_GetComp(NF_spoly_second_lead, currRing));
    }

    int len;
    m_extra.emplace_back((int) currRing->pLDeg(NF_spoly_lead, &len, currRing));
    m_extra.emplace_back((int) len);
    //m_extra.emplace_back(is_syzygy);


    GpiVariant result;
    poke("i", result, index_i);
    poke("j", result, index_j);
    poke("old_r", result, r);
    poke("lead_data", result, GpiList({m,m2,m_extra}));
    NF->push_back(result);
    start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    writePolySSI(NF_spoly, save_filename);
    stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    if (measure_timings!=0) {
      (*runtime)[(std::string) "saving partially reduced poly in NF_of_spoly"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
    }
    //std::cout<<"----- NF_spoly -----> 10.5 <-----"<<std::endl;
  }
  //std::cout<<"----- NF_spoly -----> 10.6 <-----"<<std::endl;

  p_Delete(&NF_spoly, currRing);

  //std::cout<<"----- NF_spoly -----> 11 <-----"<<std::endl;

  //std::cout<<"----- NF_spoly -----> 11.1 <-----"<<std::endl;
  //omUpdateInfo(); // MEMORY measurement broken
  //std::cout<<"----- NF_spoly -----> 11.2 <-----"<<std::endl;
  //long max_mem = om_Info.MaxBytesSystem / 1024; // MEMORY measurement broken
  long max_mem = 1L;
  //std::cout<<"----- NF_spoly -----> 11.3 <-----"<<std::endl;
  if (measure_timings!=0) {
    (*runtime)[(std::string) "memory used in NF_of_spoly"] = GpiList({-1.0, -1.0, -1.0, max_mem});
    //std::cout<<"----- NF_spoly -----> 11.4 <-----"<<std::endl;
    double current_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    //std::cout<<"----- NF_spoly -----> 11.5 <-----"<<std::endl;
    (*runtime)[ids] = GpiList({-1.0, -1.0, current_time, max_mem});
  }

  //std::cout<<"----- NF_spoly -----> 12 <-----"<<std::endl;
  #ifdef DEBUG_BBA
  std::cout << "memory(2): " << max_mem << std::endl;
  #endif
}


NO_NAME_MANGLING
poly read_generator (std::string const& base_filename,
                     int k,
                     bitset const& singular_options)
{
  init_singular (config::singularLibrary().string(),singular_options);
  //std::cout << "reading generator " << k << showOption() << std::endl;
  poly res = readPolySSI(base_filename+"intermediate_files/f"+std::to_string(k),false);
  //std::cout << "read generator " << k << showOption() << std::endl;
  return res;
}


NO_NAME_MANGLING
int read_generator_ecart(std::string const& base_filename, int k)
{
  std::string const filename = base_filename+"intermediate_files/e"+std::to_string(k);
  std::ifstream file(filename);
  int ecart;
  if (!(file >> ecart))
  {
    throw std::runtime_error("could not read generator ecart from " + filename);
  }
  return ecart;
}


NO_NAME_MANGLING
void write_generator_ecart(std::string const& base_filename, int k, int ecart)
{
  std::string const filename = base_filename+"intermediate_files/e"+std::to_string(k);
  std::ofstream file(filename, std::ios::trunc);
  if (!(file << ecart))
  {
    throw std::runtime_error("could not write generator ecart to " + filename);
  }
}


NO_NAME_MANGLING
void write_blacklist_delta(std::string const& base_filename,
                           long version,
                           GpiSet const& previous_blacklist,
                           GpiSet const& blacklist)
{
  std::string const filename = base_filename+"intermediate_files/blacklist_"+std::to_string(version);
  std::ofstream file(filename, std::ios::trunc);
  if (!file)
  {
    throw std::runtime_error("could not open blacklist delta " + filename);
  }

  auto const index_from_variant = [] (GpiVariant const& value) -> int
  {
    if (int const* index = boost::get<int>(&value))
    {
      return *index;
    }
    if (long const* index = boost::get<long>(&value))
    {
      return static_cast<int>(*index);
    }
    throw std::runtime_error("non-integer blacklist index of variant type " + std::to_string(value.which()));
  };

  for (GpiVariant const& entry : blacklist)
  {
    if (previous_blacklist.find(entry) != previous_blacklist.end())
    {
      continue;
    }

    if (boost::get<int>(&entry) != nullptr || boost::get<long>(&entry) != nullptr)
    {
      file << 'g' << ' ' << index_from_variant(entry) << '\n';
    }
    else if (entry.which() == TYPE_ID(GpiList))
    {
      GpiList const& pair = get_list(entry);
      if (pair.size() != 2)
      {
        throw std::runtime_error("invalid cancelled-pair blacklist entry");
      }
      GpiList::const_iterator it = pair.begin();
      int const i = index_from_variant(*it++);
      int const j = index_from_variant(*it);
      file << 'p' << ' ' << i << ' ' << j << '\n';
    }
    else if (entry.which() == TYPE_ID(GpiSet))
    {
      GpiSet const& pair = get_set(entry);
      if (pair.size() != 2)
      {
        throw std::runtime_error("invalid exception-pair blacklist entry");
      }
      GpiSet::const_iterator it = pair.begin();
      int const i = index_from_variant(*it++);
      int const j = index_from_variant(*it);
      file << 'e' << ' ' << i << ' ' << j << '\n';
    }
    else
    {
      throw std::runtime_error("unsupported blacklist entry type");
    }
  }

  if (!file)
  {
    throw std::runtime_error("could not write blacklist delta " + filename);
  }
}


NO_NAME_MANGLING
void read_blacklist_delta(std::string const& base_filename,
                          long version,
                          GpiSet& blacklist)
{
  std::string const filename = base_filename+"intermediate_files/blacklist_"+std::to_string(version);
  std::ifstream file(filename);
  if (!file)
  {
    throw std::runtime_error("could not open blacklist delta " + filename);
  }

  char kind;
  while (file >> kind)
  {
    int i;
    if (!(file >> i))
    {
      throw std::runtime_error("could not read blacklist delta " + filename);
    }

    if (kind == 'g')
    {
      blacklist.emplace(i);
      continue;
    }

    int j;
    if (!(file >> j))
    {
      throw std::runtime_error("could not read blacklist delta " + filename);
    }
    if (kind == 'p')
    {
      blacklist.emplace(GpiList({i,j}));
    }
    else if (kind == 'e')
    {
      blacklist.emplace(GpiSet({i,j}));
    }
    else
    {
      throw std::runtime_error("unknown blacklist delta entry in " + filename);
    }
  }

  if (!file.eof())
  {
    throw std::runtime_error("could not read blacklist delta " + filename);
  }
}


NO_NAME_MANGLING
void singular_buchberger_reduce_GB (std::string const& base_filename,
                                    std::vector<poly> const& generators,
                                    int generator_name,
                                    int generator_index,
                                    int save_index,
                                    int is_syzygy,
                                    int ngens,
                                    long syz_comp,
                                    long red_syz,
                                    bitset const& singular_options,
                                    [[maybe_unused]] bitset const& bba_options,
                                    long measure_timings,
                                    GpiMap* runtime)
{
  init_singular (config::singularLibrary().string(),singular_options);

  poly f; // poly to be reduced and saved in a file
  
  double start_time,stop_time;
  
  if (singular_options.is_element(REDSB))
  {
    ideal F = idInit(ngens-1,1);
    std::vector<poly>::const_iterator gen = generators.begin();
    int ii=0;
    for(int i=0; i<ngens; i++)
    {
      if(i==generator_index)
      {
        //f = p_Copy(*gen, currRing, currRing);
        f = *gen;
      }
      else
      {
        idInsertPolyOnPos(F, *gen, ii);
       ii++;
      }
      ++gen;
    }
    F->rank = id_RankFreeModule(F, currRing, currRing);
    if (F->rank==0) F->rank=1;
    
    // start reduction
    start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    //std::cout << "intstrat: " << (singular_options.is_element(INTSTRATEGY) ? 4 : 0) << ", red_syz: " << red_syz << ", syz_comp: " << syz_comp << std::endl;
    
    [[maybe_unused]] int status=42;
    [[maybe_unused]] std::vector<int> ecartF;
    [[maybe_unused]] int ecart = 0;
    f = SINGULAR_KERNEL_NF(F, currRing->qideal, f, red_syz==0 ? syz_comp : 0, true, singular_options, bba_options, ecart, ecartF, &status); //kNF(F, currRing->qideal, f, red_syz==0 ? syz_comp : 0, (singular_options.is_element(INTSTRATEGY) ? 4 : 0));

    //id_Delete(&F, currRing);
    long elems = (long) F->nrows * (long) F->ncols;
    if (elems>0) {omFreeSize((ADDRESS) (F->m),sizeof(poly)*elems);}
    omFreeBin((ADDRESS) F, sip_sideal_bin);

    stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    if (measure_timings!=0) {
      (*runtime)[(std::string) "applying NF in reduce_GB"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
    }
  }
  else
  {
    f = readPolySSI(base_filename+"intermediate_files/f"+std::to_string(generator_name),false);
  }
  start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  if (singular_options.is_element(INTSTRATEGY))
  {
    //f = p_Cleardenom(f, currRing);
    number c;
    p_Cleardenom_n(f, currRing, c);
    n_Delete(&c, currRing->cf);
  }
  else
  {
    p_Norm(f, currRing);
  }
  stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  if (measure_timings!=0) {
    (*runtime)[(std::string) "clearing denominators in reduce_GB"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
  }
  
  
  ring syz_ring, orig_ring;
  if(syz_comp>0) {
    syz_ring = currRing;
    orig_ring = readRingSSI(base_filename + "basering", false);
    
    poly f_tail = f;
    poly f_last = NULL;
    while (f_tail!=NULL && p_GetComp(f_tail, currRing)<=syz_comp) {
      f_last = f_tail;
      f_tail = pNext(f_tail);
    }
    if(!is_syzygy) {
      if(f_last!=NULL) {
        pNext(f_last) = NULL; // use p_Split instead?
      }
      else {
        f = NULL;
      }
    }
    
    pSubtractComp(f_tail,syz_comp);
    
    poly f_orig = f;
    poly f_tail_orig = f_tail;
    if(syz_ring!=orig_ring)
    {
      rChangeCurrRing(orig_ring);
      if(!is_syzygy) {
        f_orig      = prMoveR(f     , syz_ring, orig_ring);
      }
      f_tail_orig = prMoveR(f_tail, syz_ring, orig_ring);
      //rDelete(syz_ring);
    }
    
    
    start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    if(is_syzygy) {
      writePolySSI(f_tail_orig, base_filename + "result/s" + std::to_string(save_index));
    }
    else {
      writePolySSI(f_orig     , base_filename + "result/g" + std::to_string(save_index));
      writePolySSI(f_tail_orig, base_filename + "result/l" + std::to_string(save_index));
    }
    
    
    //change back to prevent error
    if(syz_ring!=orig_ring) {
      //if (singular_options.is_element(REDSB))
      if(!is_syzygy) {
        p_Delete(&f_orig     , currRing);
      }
      p_Delete(&f_tail_orig, currRing);
      rChangeCurrRing(syz_ring);
      rDelete(orig_ring);
    }
    if(!is_syzygy) {
      p_Delete(&f     , currRing);
    }
    p_Delete(&f_tail, currRing);
    
  }
  else {
    start_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    writePolySSI(f, base_filename + "result/g" + std::to_string(save_index));
    //if (singular_options.is_element(REDSB))
    p_Delete(&f, currRing);
  }
  
  
  stop_time = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
  if (measure_timings!=0) {
    (*runtime)[(std::string) "saving GB in files in reduce_GB"] = GpiList({-1.0, stop_time, stop_time-start_time, 1L});
  }
}

NO_NAME_MANGLING
void tail_reduce(std::vector<poly>  * generators,
                 bitset const& singular_options,
                 std::string const& from_filename,
                 std::string const& to_filename,
                 std::vector<int> & ecarts,
                 sPairQueue const& Q,
                 int i, int j)
{
  init_singular (config::singularLibrary().string(),singular_options);
  
  // read from file (and delete file)
  //std::cout << "---- 1 ----" << std::endl;
  poly f_read = readPolySSI(from_filename, true);
  
  // build reducer ideal
  //std::cout << "---- 2 ----" << std::endl;
  int ngens = generators->size();
  ideal F = idInit(ngens,1);
  std::vector<poly>::const_iterator gen = generators->begin();
  for(int i=0; i<ngens; i++)
  {
    idInsertPolyOnPos(F, *gen, i);
    ++gen;
  }
  F->rank = id_RankFreeModule(F, currRing, currRing);
  if (F->rank==0) F->rank=1;
  
  // (tail-)reduce
  //std::cout << "---- 3 ----" << std::endl;
  //std::cout << "intstrat: " << (singular_options.is_element(INTSTRATEGY) ? 4 : 0) << std::endl;
  poly f = kNF(F, currRing->qideal, f_read, 0, (singular_options.is_element(INTSTRATEGY) ? 4 : 0)); // DOES IT MAKE SENSE TO SET SYZCOMP=0 ???
  if(f_read!=f) p_Delete(&f_read, currRing);
  if (f == NULL)
  {
    throw std::runtime_error("tail_reduce: kNF returned null polynomial in tail reduction");
  }
  
  // normalize
  //std::cout << "---- 4 ----" << std::endl;
  if (singular_options.is_element(INTSTRATEGY))
  {
    number c;
    p_Cleardenom_n(f, currRing, c);
    n_Delete(&c, currRing->cf);
  }
  else
  {
    p_Norm(f, currRing);
  }
  
  // write to file and add to update_Q's generator list
  //std::cout << "---- 5 ----" << std::endl;
  writePolySSI(f, to_filename);
  generators->push_back(f);

  // TODO: put ecart calculation into NF_of_spoly (making Qdata.ecart mutable?) instead of using queue_deg_i_j
  //       but this requires implementing ecart-aware reduction rather than just using kNF!
  ecarts.push_back(queue_deg_i_j(Q, i, j) - p_FDeg(f,currRing));
}

NO_NAME_MANGLING
void save_new_gen(std::vector<poly>  * generators,
                  std::string const& from_filename,
                  std::string const& to_filename,
                  std::vector<int> & ecarts,
                  sPairQueue const& Q,
                  int i, int j,
                  bitset const& singular_options)
{
  init_singular (config::singularLibrary().string(),singular_options);
  // read from file (and delete file)
  poly f = readPolySSI(from_filename, true);
  
  writePolySSI(f, to_filename);
  generators->push_back(f);

  // TODO: put ecart calculation into NF_of_spoly (making Qdata.ecart mutable?) instead of using queue_deg_i_j
  //       but this requires implementing ecart-aware reduction rather than just using kNF!
  ecarts.push_back(queue_deg_i_j(Q, i, j) - p_FDeg(f,currRing)); 
}



// Queue operations:

NO_NAME_MANGLING
sPairQueue queue_init(std::string const& base_filename, GpiList const& lead_data, long syz_comp, bitset const& bba_options, bitset const& singular_options)
{
  init_singular (config::singularLibrary().string(),singular_options);

  bool (*sel_strat)(std::pair<std::pair<int, int>, Qdata> const& left,
                    std::pair<std::pair<int, int>, Qdata> const& right, long syz_comp);
  if (bba_options.is_element(HOMOG)) {
    sel_strat = strat_110_larger_equal;
    std::cout << 110 << std::endl;
  }
  else {
    if (bba_options.is_element(HONEY)) {
      sel_strat = strat_15_larger_equal;
      std::cout << 15 << std::endl;
    }
    else {
      if (bba_options.is_element(LEX) || singular_options.is_element(LEX)) {
        sel_strat = strat_11_larger_equal;
        std::cout << 11 << std::endl;
      }
      else {
        sel_strat = strat_0_larger_equal;
        std::cout << 0 << std::endl;
      }
    }
  }
  sPairQueue Q = new sPairQueue_class(syz_comp, sel_strat);

  // default dummy values:
  int old_r = -1;
  bool PC = false;

  // insert initial generators into Queue, except the first one which is already considered an element of the basis
  int i = 2;
  for(GpiList::const_iterator Li = lead_data.begin(); Li != lead_data.end(); ++Li,i++)
  {
    std::string save_filename = base_filename+"temporary_files/intermediate_result_"+std::to_string(i)+"_"+std::to_string(i);
    poly gen_i = readPolySSI(save_filename, false);

    poly lcm = p_CopyPowerProduct(gen_i, currRing);
    poly l_spoly = lcm;
    
    int deg_lcm = p_FDeg(lcm,currRing);
    int deg_l_spoly = p_FDeg(l_spoly,currRing);
    
    int length = 0;
    //int ecart = bba_options.is_element(HOMOG) ? (p_LDeg(gen_i,&length,currRing)-p_FDeg(gen_i,currRing)) : 0;  //WHY???
    int ecart = (p_LDeg(gen_i,&length,currRing)-p_FDeg(gen_i,currRing));
  
    Qdata data = {old_r, lcm, l_spoly, deg_lcm, deg_l_spoly, ecart, length, Q->inserts(), GpiList({}), PC};
    Q->push(std::make_pair(i,i),data);
    p_Delete(&gen_i, currRing);
  }

  return Q;
}

NO_NAME_MANGLING
sPairQueue queue_init_empty(long syz_comp, bitset const& bba_options, bitset const& singular_options)
{
  init_singular (config::singularLibrary().string(),singular_options);

  bool (*sel_strat)(std::pair<std::pair<int, int>, Qdata> const& left,
                    std::pair<std::pair<int, int>, Qdata> const& right, long syz_comp);
  if (bba_options.is_element(HOMOG)) {
    sel_strat = strat_110_larger_equal;
  }
  else {
    if (bba_options.is_element(HONEY)) {
      sel_strat = strat_15_larger_equal;
    }
    else {
      if (bba_options.is_element(LEX) || singular_options.is_element(LEX)) {
        sel_strat = strat_11_larger_equal;
      }
      else {
        sel_strat = strat_0_larger_equal;
      }
    }
  }
  sPairQueue B = new sPairQueue_class(syz_comp, sel_strat);

  return B;
}


NO_NAME_MANGLING
int queue_merge(sPairQueue Q, sPairQueue Q_new)
{
  //for (sPairQueue_class::iterator entry = Q_new->end(); entry != Q_new->begin(); )
  for (sPairQueue_class::iterator entry = Q_new->begin(); entry != Q_new->end(); ++entry)
  {
    //--entry;
    Qdata data = entry->second;
    data.insert_time = Q->inserts();

    std::pair<sPairQueue_class::iterator, bool> inserted = Q->push(entry->first, data);
    if (!inserted.second)
    {
      throw std::runtime_error("Failed to insert into queue");
    }
  }

  delete Q_new;
  Q_new = nullptr;

  return Q->size();
}

NO_NAME_MANGLING
void queue_delete(sPairQueue Q)
{
  delete Q;
  Q = nullptr;
}

NO_NAME_MANGLING
bool queue_insert(sPairQueue Q, int i, int r, int old_r, std::vector<poly> const& generators, std::vector<int> const& ecarts, bitset const& bba_options, bitset const& singular_options, std::string& prot_str, bool PC, std::vector<bool>& pairtest)
{
  init_singular (config::singularLibrary().string(),singular_options);

  //FIX: std::ofstream ijFile(base_filename+"queue/started/"+std::to_string(i)+"_"+std::to_string(j));
  //FIX: ijFile << (int) 0; // initialize old_r
  //FIX: ijFile.close();
  poly new_poly = generators[r-1];
  poly lcm = p_Lcm(generators[i-1], new_poly, currRing);
  poly l_spoly = ksCreateShortSpoly(generators[i-1], new_poly, currRing);
  
  if(lcm==NULL) 
  {
    std::cout << "lcm: " << p_String(lcm,currRing,currRing) << std::endl;
    throw std::runtime_error("LCM is NULL for indices (" + std::to_string(i) + "," + std::to_string(r) + "), lcm: " + p_String(lcm,currRing,currRing) );
  }
  if(l_spoly==NULL) 
  {
    std::cerr << "short S-polynomial is NULL for indices (" << i << "," << r << ")" << std::endl;
    std::cout << "l_spoly: " << p_String(l_spoly,currRing,currRing) << std::endl;
    std::cout << "generator i: " << p_String(generators[i-1],currRing,currRing) << std::endl;
    std::cout << "generator r: " << p_String(new_poly,currRing,currRing) << std::endl;
    prot_str = prot_str + "-("+std::to_string(i)+","+std::to_string(r)+")";
    pairtest[i-1] = true;
    return false;
  }
  else {
    int deg_lcm = p_FDeg(lcm,currRing);
    int deg_l_spoly = p_FDeg(l_spoly,currRing);

    int ecart = bba_options.is_element(HONEY) ? (std::max(ecarts[i-1], ecarts[r-1]) + (deg_lcm - deg_l_spoly)) : 0; 
    int length = 0;

    Qdata data = {old_r, lcm, l_spoly, deg_lcm, deg_l_spoly, ecart, length, Q->inserts(), GpiList({}), PC};
    Q->push(std::make_pair(i,r),data);
    return true;
  }
}

NO_NAME_MANGLING
bool queue_check_CC_and_insert(sPairQueue B, int i, int r, int old_r, std::vector<poly> const& generators, std::vector<int> const& ecarts, bitset const& bba_options, bitset const& singular_options, int& nsyzpairs, int r_is_syzygy, std::string& prot_str, bool PC, std::vector<bool>& pairtest, long& chaincrit_counter)
{
  init_singular (config::singularLibrary().string(),singular_options);

  //FIX: std::ofstream ijFile(base_filename+"queue/started/"+std::to_string(i)+"_"+std::to_string(j));
  //FIX: ijFile << (int) 0; // initialize old_r
  //FIX: ijFile.close();
  poly new_poly = generators[r-1];
  poly lcm = p_Lcm(generators[i-1], new_poly, currRing);
  poly l_spoly = ksCreateShortSpoly(generators[i-1], new_poly, currRing);
  
  if(lcm==NULL) 
  {
    std::cout << "lcm: " << p_String(lcm,currRing,currRing) << std::endl;
    throw std::runtime_error("LCM is NULL for indices (" + std::to_string(i) + "," + std::to_string(r) + "), lcm: " + p_String(lcm,currRing,currRing) );
  }
  if(l_spoly==NULL) //TODO: test instead whether the s-poly is a szygy,   red_syz=0: "save and forget": treat this s-poly as 0, 
                    //                                                    red_syz=1: keep s-pair (if it's !=0) to be reduced in NF_of_spoly but treat as 0 in delety_by_CC,
                    //                                                    red_syz=2: treat as a regular s-pair and reduce normally (if it's !=0)
  {
    std::cerr << "short S-polynomial is NULL for indices (" << i << "," << r << ")" << std::endl;
    std::cout << "l_spoly: " << p_String(l_spoly,currRing,currRing) << std::endl;
    std::cout << "generator i: " << p_String(generators[i-1],currRing,currRing) << std::endl;
    std::cout << "generator r: " << p_String(new_poly,currRing,currRing) << std::endl;
    prot_str = prot_str + "-("+std::to_string(i)+","+std::to_string(r)+")";
    pairtest[i-1] = true;
    return false;
  }
  else {
    int deg_lcm = p_FDeg(lcm,currRing);
    int deg_l_spoly = p_FDeg(l_spoly,currRing);
    
    int ecart_lcm = bba_options.is_element(HONEY) ? std::max(ecarts[i-1], ecarts[r-1]) : 0; //TODO: maybe save this to use in sugar divisibility checks? And...
    int ecart = bba_options.is_element(HONEY) ? (ecart_lcm + deg_lcm - deg_l_spoly) : 0; 
    int length = 0;

      // check CC against elements already in Q_new: (as in SINGULAR's implementation in enterOnePairNormal):
      if (singular_options.is_element(SUGARCRIT)) {
        for (sPairQueue_class::iterator itB = B->begin(); itB != B->end();)
        {
          if(p_LmEqual(itB->second.lcm, lcm, currRing)) {
            ++itB;
            continue;
          }
          //int cmp = pDivComp(itB->second.lcm, lcm);
          int ecart_B = itB->second.ecart; // - itB->second.deg_lcm + itB->second.deg_l_spoly;    //TODO: ... then use ecart_lcm instead of ecart here?
          if (pDivisibleBy(itB->second.lcm, lcm) && ecart_B <= ecart_lcm) { 
            chaincrit_counter++;
            p_Delete(&lcm,currRing);
            p_Delete(&l_spoly,currRing);
            return false;
          }
          if (pDivisibleBy(lcm, itB->second.lcm) && ecart_B >= ecart_lcm) {
            chaincrit_counter++;
            nsyzpairs -= r_is_syzygy;
            itB = B->erase(itB);
          }
          else
            ++itB;
        }
      }
      else {
        for (sPairQueue_class::iterator itB = B->begin(); itB != B->end();)
        {
          if(p_LmEqual(itB->second.lcm, lcm, currRing)) {
            ++itB;
            continue;
          }
          //int cmp = pDivComp(itB->second.lcm, lcm);
          if (pDivisibleBy(itB->second.lcm, lcm)) {
            chaincrit_counter++;
            p_Delete(&lcm,currRing);
            p_Delete(&l_spoly,currRing);
            return false;
          }
          if (pDivisibleBy(lcm, itB->second.lcm)) {
            chaincrit_counter++;
            nsyzpairs -= r_is_syzygy;
            itB = B->erase(itB);
          }
          else
            ++itB;
        }
      }

    Qdata data = {old_r, lcm, l_spoly, deg_lcm, deg_l_spoly, ecart, length, B->inserts(), GpiList({}), PC};
    B->push(std::make_pair(i,r),data);
    return true;
  }
}

NO_NAME_MANGLING
void queue_mark_paused_i_j(sPairQueue Q, int i, int j, GpiVariant NF) // mark index (i,j) in Q as paused
{
  GpiList new_lead = get_list(peek("lead_data",NF)->get());
	int old_r = boost::get<int>(peek("old_r",NF)->get());
  #ifdef DEBUG_BBA
  size_t Qs = Q->size();
  std::cout << "queue_mark_paused_i_j (" << i << "," << j << "), size="<<Qs<<"\n";
  #endif
  std::pair<int,int> indices = std::make_pair(std::min(i,j),std::max(i,j));
  //FIX: std::ofstream ijFile(base_filename+"queue/started/"+std::to_string(std::min(i,j))+"_"+std::to_string(std::max(i,j)));
  //FIX: ijFile << old_r;
  //FIX: ijFile.close();

  //QUEUE std::cout << "  queue_mark_paused_i_j before: test_key=" << Q->test_key(indices) << std::endl;
  sPairQueue_class::iterator itQ = Q->find(indices);
  if (itQ!=Q->end()) {
    (itQ->second).old_r = old_r;
    (itQ->second).new_lead = new_lead;
  }
  //QUEUE std::cout << "  queue_mark_paused_i_j after:  test_key=" << Q->test_key(indices) << std::endl;
  #ifdef DEBUG_BBA
  std::cout << "queue size in queue_mark_paused_i_j: "<<Qs<<" ---> "<<Q->size()<<"\n";
  #endif

  //return itQ;
}

NO_NAME_MANGLING
int queue_delete_i_j(sPairQueue Q, int i, int j, [[maybe_unused]] std::string to_filename, int& nsyzpairs, int i_is_syzygy, bool* deleted) // remove index (i,j) from Q
{
  #ifdef DEBUG_BBA
  size_t Qs = Q->size();
  std::cout << "queue_delete_i_j (" << i << "," << j << "), size="<<Qs<<"\n";
  #endif
  std::pair<int,int> indices = std::make_pair(std::min(i,j),std::max(i,j));

  //FIX: std::remove((base_filename+"queue/started/"+std::to_string(std::min(i,j))+"_"+std::to_string(std::max(i,j))).c_str());
  //FIX: std::ofstream ijFile(base_filename+"queue/"+to_filename+"/"+std::to_string(std::min(i,j))+"_"+std::to_string(std::max(i,j))); ijFile.close();

  sPairQueue_class::iterator itQ = Q->end();
  if (Q->contains_key(indices)) {
    if (deleted!=NULL) {*deleted=true;}
    nsyzpairs -= i_is_syzygy; // if i is a syzygy, then all pairs (i,k) are syzygy pairs and we must decrease the counter
    //QUEUE std::cout << "  queue_delete_i_j before: test_key=" << Q->test_key(indices) << std::endl;
    itQ = Q->erase(indices);
    //QUEUE std::cout << "  queue_delete_i_j after:  test_key=" << Q->test_key(indices) << std::endl;
  }
  else {
    if (deleted!=NULL) {*deleted=false;}
  }
  //Q->erase(Qind[indices]);
  //Qind.erase(indices);
  #ifdef DEBUG_BBA
  std::cout << "queue size in queue_delete_i_j: "<<Qs<<" ---> "<<Q->size()<<"\n";
  #endif

  return Q->size();
  //return itQ;
}

NO_NAME_MANGLING
int queue_delete_i(sPairQueue Q, int i, int r, [[maybe_unused]] std::string to_filename, int& nsyzpairs, int i_is_syzygy) // remove indices (i,j) and (j,i) from Q (for all j)
{
  #ifdef DEBUG_BBA
  size_t Qs = Q->size();
  std::cout << "queue_delete_i (" << i << ")\n";
  #endif
  for (int k=1; k<=r; k++)
  {
    std::pair<int,int> indices = std::make_pair(std::min(i,k),std::max(i,k));
    if(Q->contains_key(indices))
    {
      //std::cout << "\n("<<std::min(i,k)<<","<<std::max(i,k)<<")" << " == " << "("<< boost::get<int>((*Qind[indices]).front()) <<","<< boost::get<int>(*std::next((*Qind[indices]).begin())) <<")" << "\n";
      //GpiList data = Q->get_value(indices);// *(Qind[indices]);
      if (Q->contains_key(indices)) {
        nsyzpairs -= i_is_syzygy; // if i is a syzygy, then all pairs (i,k) are syzygy pairs and we must decrease the counter
        //QUEUE std::cout << " queue_delete_i  before: test_key=" << Q->test_key(indices) << std::endl;
        Q->erase(indices);
        //QUEUE std::cout << " queue_delete_i  after:  test_key=" << Q->test_key(indices) << std::endl; 
      }
      //FIX: std::remove((base_filename+"queue/started/"+std::to_string(std::min(i,k))+"_"+std::to_string(std::max(i,k))).c_str());
      //FIX: std::ofstream ijFile (base_filename+"queue/"+to_filename+"/"+std::to_string(std::min(i,k))+"_"+std::to_string(std::max(i,k))); ijFile.close();
    }
  }
  #ifdef DEBUG_BBA
  std::cout << "queue size in queue_delete_i: "<<Qs<<" ---> "<<Q->size()<<"\n";
  #endif
  return Q->size();
}

NO_NAME_MANGLING
int queue_delete_by_CC(sPairQueue Q,
                        int r,
                        std::vector<std::vector<std::vector<int> > > const& Mvec,
                        GpiSet& new_blacklist,
                        int& nsyzpairs,
                        int r_is_syzygy,
                        long& chaincrit_counter,
                        long& cancelled_s_pair_counter
#ifdef DEBUGFILE_BBA
                        , std::ofstream& debugfile
#endif
                        )
{
  #ifdef DEBUGFILE_BBA
  bool first=true;
  #endif
  for (sPairQueue_class::iterator Qk=Q->begin(); Qk!=Q->end(); )
  {
    //int ii = boost::get<int>(get_list(*Qk).front());
    //int jj = boost::get<int>(*std::next(get_list(*Qk).begin()));
    int ii = (Qk->first).first;
    int jj = (Qk->first).second;

    if(ii==jj) // skip pairs (i,i) where both indices are the same as they represent the i-th input generator instead of an s-pair!
    {
      ++Qk;
    }
    else
    {
      std::vector<int> lcm_i_j = lcm(Mvec[ii-1][0],Mvec[jj-1][0]);
      
      if(test_CC(lcm_i_j, Mvec[ii-1][0], Mvec[jj-1][0], Mvec[r-1][0]))
      {
        std::vector<int> lcm_i_r = lcm(Mvec[ii-1][0], Mvec[r-1][0]);
        std::vector<int> lcm_j_r = lcm(Mvec[jj-1][0], Mvec[r-1][0]);
        if(!equal(lcm_i_r,lcm_i_j) && !equal(lcm_j_r,lcm_i_j))
        {
          #ifdef DEBUGFILE_BBA
          if (first)  {
            debugfile << "CC: removing indices ";
            first = false;
          }
          //debugfile << "("<<ii<<","<<jj<<","<<(Qk->second).old_r<<") ";
          PRINT_SPAIR_DEBUGFILE(debugfile, Qk); 
          #endif
          new_blacklist.emplace(GpiList({ii,jj}));
          Qk = Q->erase(Qk);
          nsyzpairs -= r_is_syzygy;
          //Qind.erase(std::make_pair(ii,jj));
          chaincrit_counter++;
          cancelled_s_pair_counter++;
          //FIX: std::remove((base_filename+"queue/started/"+std::to_string(std::min(ii,jj))+"_"+std::to_string(std::max(ii,jj))).c_str());
          //FIX: std::ofstream ijFile(base_filename+"queue/cancelled_s_pair/"+std::to_string(std::min(ii,jj))+"_"+std::to_string(std::max(ii,jj))); ijFile.close();
        }
        else {++Qk;}
      }
      else {++Qk;}
    }
  }
  #ifdef DEBUGFILE_BBA
  if (!first) debugfile << "\n";
  #endif
  return Q->size();
}

NO_NAME_MANGLING
int queue_delete_by_CC_and_merge(sPairQueue Q,
                                 sPairQueue Q_new,
                                 int r,
                                 std::vector<poly> const& generators,
                                 std::vector<int> const& ecarts,
                                 GpiSet& new_blacklist,
                                 int& nsyzpairs,
                                 int r_is_syzygy,
                                 bitset const& singular_options,
                                 bitset const& bba_options, 
                                 long& chaincrit_counter,
                                 long& cancelled_s_pair_counter,
                                 std::vector<bool> const& pairtest
#ifdef DEBUGFILE_BBA
                                  , std::ofstream& debugfile
#endif
                       )
{
  
  #ifdef DEBUGFILE_BBA
  displayQ(Q_new, debugfile, "\nBinit");
  debugfile << "\nCC: removing indices from Q_new=B (1st) ";
  #endif

  poly new_poly = generators[r-1];

  // (1) for s-polynomials spoly(i,r) that are 0, apply CC to all pairs (j,r) in Q_new
  for(std::vector<bool>::size_type i=1; i<=pairtest.size(); ++i)
  {
    if (pairtest[i-1]) { // i.e. spoly(i,r)=0
      for(sPairQueue_class::iterator itQ=Q_new->begin(); itQ!=Q_new->end();) 
      {
        if(pDivisibleBy(generators[i-1], itQ->second.lcm)) {  // we know that itQ->first.second==r as itQ is from Q_new
          #ifdef DEBUGFILE_BBA
          PRINT_SPAIR_DEBUGFILE(debugfile, itQ); 
          #endif
          chaincrit_counter++;
          nsyzpairs -= r_is_syzygy;
          itQ = Q_new->erase(itQ);
        }
        else {++itQ;}
      }
    }
  }

    
  #ifdef DEBUGFILE_BBA
  debugfile << "\nCC: removing indices from Q ";
  #endif

  // (2) apply CC to remove old elements from Q, 
  //     only remove (i,j) if L(r)|lcm(i,j) and lcm(i,r) != lcm(i,j) != lcm(j,r)  (thus also lcm(j,r) != lcm(i,r))
  //     removes elements that might have already been started -> BLACKLIST
  if (bba_options.is_element(GEBAUER) && singular_options.is_element(SUGARCRIT)) {
    for(sPairQueue_class::iterator itQ=Q->begin(); itQ!=Q->end();) 
    {
      int i = itQ->first.first;
      int j = itQ->first.second;
      if (ecarts[r-1] <= itQ->second.ecart && pCompareChain(new_poly, generators[i-1], generators[j-1], itQ->second.lcm)) {
        #ifdef DEBUGFILE_BBA
        PRINT_SPAIR_DEBUGFILE(debugfile, itQ); 
        #endif
        chaincrit_counter++;
        nsyzpairs -= r_is_syzygy;
        cancelled_s_pair_counter++;
        new_blacklist.emplace(GpiList({i,j}));
        itQ = Q->erase(itQ);
      }
      else {++itQ;}
    }
  }
  else {
    for(sPairQueue_class::iterator itQ=Q->begin(); itQ!=Q->end();) 
    {
      int i = itQ->first.first;
      int j = itQ->first.second;
      if (pCompareChain(new_poly, generators[i-1], generators[j-1], itQ->second.lcm)) {
        #ifdef DEBUGFILE_BBA
        PRINT_SPAIR_DEBUGFILE(debugfile, itQ); 
        #endif
        chaincrit_counter++;
        nsyzpairs -= r_is_syzygy;
        cancelled_s_pair_counter++;
        new_blacklist.emplace(GpiList({i,j}));
        itQ = Q->erase(itQ);
      }
      else {++itQ;}
    }
  }


  // (3) apply CC in (some of the) cases where two or more lcm's are equal
  if(bba_options.is_element(GEBAUER)) 
  {
    #ifdef DEBUGFILE_BBA
    debugfile << "\nCC: removing indices from Q_new=B (2nd) ";
    #endif
    // (3a) GEBAUER-MÖLLER (eliminating only new elements)
    if(singular_options.is_element(SUGARCRIT)) 
    {
      for(sPairQueue_class::iterator spair_i_r=Q_new->begin(); spair_i_r!=Q_new->end();) 
      {     
        bool deleted=false;
        for(sPairQueue_class::iterator spair_j_r=std::next(spair_i_r); spair_j_r!=Q_new->end();)
        {
          if (pLmEqual(spair_i_r->second.lcm, spair_j_r->second.lcm)) {
            chaincrit_counter++;
            nsyzpairs -= r_is_syzygy;
            if (spair_i_r->second.ecart <= spair_j_r->second.ecart)  {
              #ifdef DEBUGFILE_BBA
              PRINT_SPAIR_DEBUGFILE(debugfile, spair_j_r); 
              #endif
              spair_j_r = Q_new->erase(spair_j_r);
            }
            else {
              #ifdef DEBUGFILE_BBA
              PRINT_SPAIR_DEBUGFILE(debugfile, spair_i_r); 
              #endif
              spair_i_r = Q_new->erase(spair_i_r);
              deleted=true;
              break;
            }
          }
          else 
            ++spair_j_r;
        }
        if (!deleted)
          ++spair_i_r;
      }
    }
    else 
    {
      for(sPairQueue_class::iterator spair_i_r=Q_new->begin(); spair_i_r!=Q_new->end(); ++spair_i_r) 
      {
        for(sPairQueue_class::iterator spair_j_r=std::next(spair_i_r); spair_j_r!=Q_new->end();) 
        {
          if (pLmEqual(spair_i_r->second.lcm, spair_j_r->second.lcm)) {
            #ifdef DEBUGFILE_BBA
            PRINT_SPAIR_DEBUGFILE(debugfile, spair_j_r); 
            #endif
            chaincrit_counter++;
            nsyzpairs -= r_is_syzygy;
            spair_j_r = Q_new->erase(spair_j_r);
          }
          else 
            ++spair_j_r;
        }
      }
    }

    // (3b) merge into Q
    #ifdef DEBUGFILE_BBA
    displayQ(Q_new, debugfile, "\nB");
    #endif
    queue_merge(Q, Q_new);
  }
  else 
  {
    // (3a) merge into Q    
    #ifdef DEBUGFILE_BBA
    displayQ(Q_new, debugfile, "\nB");
    //displayQ(Q, debugfile, "\nQ");
    #endif

    queue_merge(Q, Q_new);

    #ifdef DEBUGFILE_BBA
    displayQ(Q, debugfile, "\nQ+B");
    debugfile << "\nCC: removing indices from Q+B ";
    
    #endif


    // (3b) modified GEBAUER-MÖLLER to eliminate some of the new elements, but
    //      whenever possible remove old elements from Q instead
    //      (as in SINGULAR's implementation in chainCritNormal)
    //      removes elements that might have already been started -> BLACKLIST
    std::vector<bool> marked(r-1, false);
    for(sPairQueue_class::iterator spair_i_r=Q->begin(); spair_i_r!=Q->end(); ++spair_i_r) 
    {
      if (spair_i_r->first.second==r) {
        if (marked[spair_i_r->first.first-1])
          continue;
        for(sPairQueue_class::iterator spair_j_r=std::next(spair_i_r); spair_j_r!=Q->end();)
        {
          bool deleted=false;
          if (spair_j_r->first.second==r) {
            if (marked[spair_j_r->first.first-1]) {
              ++spair_j_r;
              continue;
            }
            if (pLmEqual(spair_i_r->second.lcm, spair_j_r->second.lcm)) {
              chaincrit_counter++;
              nsyzpairs -= r_is_syzygy;
              int i = spair_i_r->first.first;
              int j = spair_j_r->first.first;
              sPairQueue_class::iterator spair_i_j = Q->find(std::make_pair(std::min(i,j), std::max(i,j)));
              if (spair_i_j != Q->end() && Q->is_before(spair_j_r, spair_i_j)     && 
                  !pLmEqual(spair_i_r->second.l_spoly, spair_i_j->second.l_spoly) && 
                  pDivisibleBy(new_poly, spair_i_j->second.lcm)) 
              {
                #ifdef DEBUGFILE_BBA
                PRINT_SPAIR_DEBUGFILE(debugfile, spair_i_j); 
                #endif
                marked[j-1] = true;
                cancelled_s_pair_counter++;
                new_blacklist.emplace(GpiList({i,j}));
                Q->erase(spair_i_j);
              }
              else
              {
                #ifdef DEBUGFILE_BBA
                PRINT_SPAIR_DEBUGFILE(debugfile, spair_j_r); 
                #endif
                spair_j_r = Q->erase(spair_j_r);
                deleted=true;
              }
            }
          }
          if (!deleted)
            ++spair_j_r;
        }
      }
    }
  }

  #ifdef DEBUGFILE_BBA
  debugfile << "\n";
  #endif

  return Q->size();
}

NO_NAME_MANGLING
std::pair<std::pair<int,int>,std::pair<int,GpiList>> queue_top(sPairQueue Q)
{
  return std::make_pair(Q->begin()->first,std::make_pair((Q->begin()->second).old_r,(Q->begin()->second).new_lead));
}

NO_NAME_MANGLING
void queue_get_job_list(sPairQueue Q,
                        long head_size,
                        int r,
                        GpiSet const& syzygy_indices,
                        GpiList& job_queue
#ifdef DEBUGFILE_BBA
                        , std::ofstream& debugfile
#endif
                        )
{
  #ifdef DEBUGFILE_BBA
  bool first=true;
  #endif
  int insert_counter=0;
  for (sPairQueue_class::iterator entry=Q->begin(); insert_counter<head_size &&  entry!=Q->end(); ++entry)
  {
    #ifdef DEBUGFILE_BBA
    if (first) {
      debugfile << "starting jobs: ";
      first = false;
    }
    #endif
    std::pair<int,int> indices = entry->first;
    int old_r = (entry->second).old_r;
    bool PC = (entry->second).PC;
    int ecart = (entry->second).ecart;
    int deg_l_spoly = (entry->second).deg_l_spoly;
    if (old_r>=r) {continue;} // withhold s-pair from the job-queue until r has increased!

    #ifdef DEBUG_BBA
    std::cout << "adding " << indices.first << "," << indices.second << " (old_r="<<old_r<<") to job_queue, syzygy=(" << (syzygy_indices.find(indices.first)!=syzygy_indices.end() ? 1 : 0) << "," << (syzygy_indices.find(indices.second)!=syzygy_indices.end() ? 1 : 0) << "), PC: " << (PC ? 1 : 0) << std::endl;
    #endif
    #ifdef DEBUGFILE_BBA
    debugfile <<"("<<indices.first<<","<<indices.second<<") ";
    //debugfile <<"("<<indices.first<<","<<indices.second<<","<<old_r<<") ";
    #endif


    job_queue.emplace_back(GpiList({indices.first, indices.second, old_r, (int) (PC ? 2 : (syzygy_indices.find(indices.first)!=syzygy_indices.end() ? 1 : 0)), ecart, deg_l_spoly}));
    insert_counter++;
  }
  #ifdef DEBUGFILE_BBA
  if (!first)	debugfile << "\n";
  #endif
}

NO_NAME_MANGLING
std::size_t queue_size(sPairQueue Q)
{
  return Q->size();
}

NO_NAME_MANGLING
int queue_deg_i_j(sPairQueue Q, int i, int j)
{
  std::pair<int,int> indices = std::make_pair(std::min(i,j),std::max(i,j));
  sPairQueue_class::iterator itQ = Q->find(indices);
  if (itQ!=Q->end()) {
    Qdata const& data = itQ->second;
    return data.deg_l_spoly + data.ecart;
  }
  else {
    throw std::runtime_error("s-pair not found in queue");
  }
}

NO_NAME_MANGLING
int queue_lead_deg(sPairQueue Q)
{
  Qdata const& data = Q->front_value();
  return data.deg_l_spoly + data.ecart;
}


NO_NAME_MANGLING
std::vector<int> init_ecarts(poly g1, bitset const& singular_options)
{
  init_singular (config::singularLibrary().string(),singular_options);

  // initializing ecarts based on the first generator
  std::vector<int> ecarts;
  int l = 0;
  ecarts.push_back(p_LDeg(g1,&l,currRing)-p_FDeg(g1,currRing));
  return ecarts;
}

NO_NAME_MANGLING
std::string poly_to_string(poly p, bitset const& singular_options)
{
  init_singular (config::singularLibrary().string(),singular_options);
  char* raw = p_String(p, currRing, currRing);
  std::string text(raw);
  omFree(raw);
  return text;
}

NO_NAME_MANGLING
void displayQ(sPairQueue Q, std::ofstream& debugfile, std::string name) // for debugging
{
  debugfile << name << "("<<Q->size()<<"): ";
  #ifdef DEBUG_BBA
  std::cout << name << "("<<Q->size()<<"): " << std::endl;
  #endif
  for (sPairQueue_class::const_iterator itQ = Q->begin(); itQ!=Q->end(); ++itQ)
  {
    int index_i = (itQ->first ).first;
    int index_j = (itQ->first ).second;
    #ifdef DEBUG_BBA
    //int old_r   = (itQ->second).old_r;
    //std::cout << "    ("<< index_i<<","<<index_j<<","<<old_r<<")" << std::endl;
    #endif
    debugfile << "("<< index_i<<","<<index_j<<") ";
    //debugfile << "("<< index_i<<","<<index_j<<","<<old_r<<") ";
  }
}
