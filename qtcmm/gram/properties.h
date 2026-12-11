
/* properties.h */

#ifndef __PROG_PROPERTIES_H__
#define __PROG_PROPERTIES_H__

#include "grammar.h"

OPEN_NAMESPACE

class GramBrowser // data for object browser and property table
{
   public:
      GramEnv * env;
      GramConfig * conf;

      string conv_func_name (string type);

      void code_enum_type (EnumType * type);
      void code_enum_types ();

      void code_properties (Class * cls);
      void code_subitems (Class * cls);
      void code_type_name (Class * cls);

      // void code_func (string func_name, string type_name);

      void code_ifc_method (Class * cls, string func_name, string type_name);
      void code_ifc_types ();

      void code_output ();

      GramBrowser ();
};

CLOSE_NAMESPACE

#endif /* __PROG_PROPERTIES_H__ */
