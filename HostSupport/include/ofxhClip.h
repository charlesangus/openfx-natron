
/*
Software License :

Copyright (c) 2007-2009, The Open Effects Association Ltd.  All Rights Reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
      this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice,
      this list of conditions and the following disclaimer in the documentation
      and/or other materials provided with the distribution.
    * Neither the name The Open Effects Association Ltd, nor the names of its 
      contributors may be used to endorse or promote products derived from this
      software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef OFX_CLIP_H
#define OFX_CLIP_H

#include <map>
#ifdef OFX_SUPPORTS_METADATA
#if __cplusplus < 201103L
#error "OFX_SUPPORTS_METADATA needs C++11 or later"
#endif
#include <atomic>
#include <mutex>
#endif

#include "ofxImageEffect.h"
#include "ofxhUtilities.h"

namespace OFX {

  namespace Host {

    namespace ImageEffect {
      // forward declarations
      class Image;
      class Instance;
#   ifdef OFX_SUPPORTS_OPENGLRENDER
      class Texture;
#   endif

      /// Base to both descriptor and instance it 
      /// is used to basically fetch common properties 
      /// by function name
      class ClipBase {
      protected :
        Property::Set _properties;   
        
      public :
        /// base ctor, for a descriptor
        ClipBase();
        
        virtual ~ClipBase() { }

        /// ctor, when copy constructing an instance from a descripto
        explicit ClipBase(const ClipBase &other);

        /// name of the clip
        const std::string &getName() const
        {
          return _properties.getStringProperty(kOfxPropName);
        }

        /// name of the clip
        const std::string &getShortLabel() const;
        
        /// name of the clip
        const std::string &getLabel() const;
        
        /// name of the clip
        const std::string &getLongLabel() const;

#     ifdef OFX_EXTENSIONS_NUCLEON
        /// doc of the clip
        const std::string &getHint() const;

        /// is the clip secret
        bool isSecret() const;
#     endif

        /// return a std::vector of supported comp
        const std::vector<std::string> &getSupportedComponents() const;
        
        /// is the given component supported
        bool isSupportedComponent(const std::string &comp) const;

        /// does the clip do random temporal access
        bool temporalAccess() const;

        /// is the clip optional
        bool isOptional() const;

        /// is the clip a nominal 'mask' clip
        bool isMask() const;
        
        /// how does this clip like fielded images to be presented to it
        const std::string &getFieldExtraction() const;

        /// is the clip a nominal 'mask' clip
        bool supportsTiles() const;

#ifdef OFX_EXTENSIONS_NUKE
        /// can a kFnOfxPropMatrix2D be attached to images on this clip
        bool canTransform() const;
#endif

#ifdef OFX_EXTENSIONS_NUCLEON
        // can a distortion function be attached to images on this clip
        bool canDistort() const;
#endif

        /// get property set, const version
        const Property::Set &getProps() const;

        /// get property set , non const version
        Property::Set &getProps(); 

        /// get a handle on the properties of the clip descriptor for the C api
        OfxPropertySetHandle getPropHandle() const;

        /// get a handle on the clip descriptor/instance for the C api
        OfxImageClipHandle getHandle() const;

        virtual bool verifyMagic() {
          return true;
        }
      };
      
        /// a clip descriptor
      class ClipDescriptor : public ClipBase {
      public:
        /// constructor
        ClipDescriptor(const std::string &name);
        
        /// is the clip an output clip
        bool isOutput() const {return  getName() == kOfxImageEffectOutputClipName; }
      };

#     ifdef OFX_SUPPORTS_METADATA
      /// a metadata property set, as vended by ClipInstance::getMetadata for a clip's image at
      /// a given time and by Instance::getOutputMetadata for an effect to write into
      ///
      /// This is reference counted in the same way as ImageBase: it is constructed with a
      /// count of one, addReference() takes a further reference, and releaseReference()
      /// drops one and deletes the set when the last is gone.
      class MetadataSet : public Property::Set {
      protected :
        std::atomic<int> _referenceCount;  ///< reference count on this metadata set
        bool _writable;       ///< may the metadata suite's set entry points write keys into this
        bool _pluginOwned;    ///< is a plugin holding a reference which metadataRelease drops

      public :
        /// ctor, makes an empty metadata set
        MetadataSet(bool writable = false, bool pluginOwned = true);

        virtual ~MetadataSet();

        /// get a handle on the metadata set for the C api
        OfxPropertySetHandle getPropHandle() const { return Property::Set::getHandle(); }

        /// may a plugin write keys into this set
        bool isWritable() const {return _writable;}

        /// may a plugin release this set
        bool isPluginOwned() const {return _pluginOwned;}

        /// release the reference count, which, if zero, deletes this
        void releaseReference();

        /// add a reference to this metadata set
        void addReference() {_referenceCount++;}
      };
#     endif // OFX_SUPPORTS_METADATA

      /// a clip instance
      class ClipInstance : public ClipBase
                         , protected Property::GetHook
                         , protected Property::NotifyHook {
      protected:
        ImageEffect::Instance*  _effectInstance; ///< image effect instance
        bool  _isOutput;                         ///< are we the output clip
        std::string             _pixelDepth;     ///< what is the bit depth we is at. Set during the clip prefernces action.
        std::string             _components;     ///< what components do we have.  Set during the clip prefernces action.
#       ifdef OFX_SUPPORTS_METADATA
        std::map<OfxTime, MetadataSet*> _metadataCache; ///< metadata sets vended by getMetadata(), keyed by time, one reference held per entry
        std::mutex _metadataCacheMutex;                 ///< guards every access to _metadataCache, and is never held across a call that can reach another clip
        unsigned _metadataGeneration;                   ///< bumped by invalidateMetadata(), so that a set derived from state a concurrent invalidation has replaced is not cached
#       endif

      public:
        ClipInstance(ImageEffect::Instance* effectInstance, ClipDescriptor& desc);

        virtual ~ClipInstance();

#     ifdef OFX_EXTENSIONS_NUCLEON
        // callback which should set secret state as appropriate
        virtual void setSecret();
        
        /// callback which should update label
        virtual void setLabel();

        /// callback which should update hint
        virtual void setHint();
#     endif

        /// is the clip an output clip
        bool isOutput() const {return  _isOutput;}

        /// notify override properties
        virtual void notify(const std::string &name, bool isSingle, int indexOrN)  OFX_EXCEPTION_SPEC;
        
        /// get hook override
        virtual void reset(const std::string &name) OFX_EXCEPTION_SPEC;

        // get the virtuals for viewport size, pixel scale, background colour
        virtual double getDoubleProperty(const std::string &name, int index) const OFX_EXCEPTION_SPEC;

        // get the virtuals for viewport size, pixel scale, background colour
        virtual void getDoublePropertyN(const std::string &name, double *values, int count) const  OFX_EXCEPTION_SPEC;

        // get the virtuals for viewport size, pixel scale, background colour
        virtual int getIntProperty(const std::string &name, int index) const  OFX_EXCEPTION_SPEC;

        // get the virtuals for viewport size, pixel scale, background colour
        virtual void getIntPropertyN(const std::string &name, int *values, int count) const  OFX_EXCEPTION_SPEC;

        // get the virtuals for viewport size, pixel scale, background colour
        virtual const std::string &getStringProperty(const std::string &name, int index) const  OFX_EXCEPTION_SPEC;
                             
        // fetch  multiple values in a multi-dimension property
        virtual void getStringPropertyN(const std::string &name, const char** values, int count) const OFX_EXCEPTION_SPEC;

        // get hook virtuals
        virtual int  getDimension(const std::string &name) const OFX_EXCEPTION_SPEC;

        // instance changed action
        OfxStatus instanceChangedAction(const std::string &why,
                                        OfxTime     time,
                                        OfxPointD   renderScale);

        // properties of an instance that are live

        /// Pixel Depth - fetch depth of all chromatic component in this clip
        ///
        ///  kOfxBitDepthNone (implying a clip is unconnected, not valid for an image)
        ///  kOfxBitDepthByte
        ///  kOfxBitDepthShort
        ///  kOfxBitDepthHalf
        ///  kOfxBitDepthFloat
        virtual const std::string &getPixelDepth() const;

        /// set the current pixel depth
        /// called by clip preferences action 
        void setPixelDepth(const std::string &s);

        /// Components that can be fetched from this clip -
        ///
        /// kOfxImageComponentNone (implying a clip is unconnected, not valid for an image)
        /// kOfxImageComponentRGBA
        /// kOfxImageComponentRGB
        /// kOfxImageComponentAlpha
        /// and any custom ones you may think of
        virtual const std::string &getComponents() const;

        /// set the current set of components
        /// called by clip preferences action 
        virtual void setComponents(const std::string &s);
                             
#ifdef OFX_EXTENSIONS_NUKE
        /// Returns the components present on the effect. Much like getComponents() it can also
        /// return components from other planes.
        /// Returns a vector since the function getStringPropertyN does not exist. Only getStringProperty
        /// with an index exists.
        virtual const std::vector<std::string>& getComponentsPresent() const OFX_EXCEPTION_SPEC;
                            
#endif

        /// Get the Raw Unmapped Pixel Depth from the host for chromatic planes
        ///
        /// \returns
        ///    - kOfxBitDepthNone (implying a clip is unconnected image)
        ///    - kOfxBitDepthByte
        ///    - kOfxBitDepthShort
        ///    - kOfxBitDepthHalf
        ///    - kOfxBitDepthFloat
        virtual const std::string &getUnmappedBitDepth() const = 0;

        /// Get the Raw Unmapped Components from the host
        ///
        /// \returns
        ///     - kOfxImageComponentNone (implying a clip is unconnected, not valid for an image)
        ///     - kOfxImageComponentRGBA
        ///     - kOfxImageComponentAlpha
        virtual const std::string &getUnmappedComponents() const = 0;

        // PreMultiplication -
        //
        //  kOfxImageOpaque - the image is opaque and so has no premultiplication state
        //  kOfxImagePreMultiplied - the image is premultiplied by it's alpha
        //  kOfxImageUnPreMultiplied - the image is unpremultiplied
        virtual const std::string &getPremult() const = 0;

#ifdef OFX_EXTENSIONS_NUCLEON
        // Format -
        // The format of the clip or image (in pixel coordinates)
        virtual OfxRectI getFormat() const = 0;
#endif

        // Pixel Aspect Ratio -
        //
        //  The pixel aspect ratio of a clip or image.
        virtual double getAspectRatio() const = 0;

        // Frame Rate -
        //
        //  The frame rate of a clip or instance's project.
        virtual double getFrameRate() const = 0;

        // Frame Range (startFrame, endFrame) -
        //
        //  The frame range over which a clip has images.
        virtual void getFrameRange(double &startFrame, double &endFrame) const = 0;

        /// Field Order - Which spatial field occurs temporally first in a frame.
        /// \returns 
        ///  - kOfxImageFieldNone - the clip material is unfielded
        ///  - kOfxImageFieldLower - the clip material is fielded, with image rows 0,2,4.... occuring first in a frame
        ///  - kOfxImageFieldUpper - the clip material is fielded, with image rows line 1,3,5.... occuring first in a frame
        virtual const std::string &getFieldOrder() const = 0;
        
        // Connected -
        //
        //  Says whether the clip is actually connected at the moment.
        virtual bool getConnected() const = 0;

        // Unmapped Frame Rate -
        //
        //  The unmapped frame rate.
        virtual double getUnmappedFrameRate() const = 0;

        // Unmapped Frame Range -
        //
        //  The unmapped frame range over which an output clip has images.
        virtual void getUnmappedFrameRange(double &unmappedStartFrame, double &unmappedEndFrame) const = 0;

        // Continuous Samples -
        //
        //  0 if the images can only be sampled at discreet times (eg: the clip is a sequence of frames),
        //  1 if the images can only be sampled continuously (eg: the clip is infact an animating roto spline and can be rendered anywhen). 
        virtual bool getContinuousSamples() const = 0;

        /// override this to fill in the image at the given time.
        /// The bounds of the image on the image plane should be 
        /// 'appropriate', typically the value returned in getRegionsOfInterest
        /// on the effect instance. Outside a render call, the optionalBounds should
        /// be 'appropriate' for the.
        /// If bounds is not null, fetch the indicated section of the canonical image plane.
        /// ofxImageEffect.h requires a separate image handle per fetch, even for identical
        /// arguments, so return a distinct object from each call and share the pixel data
        /// by reference counting the buffer rather than the image object.
        virtual ImageEffect::Image* getImage(OfxTime time, const OfxRectD *optionalBounds) = 0;

#     ifdef OFX_SUPPORTS_METADATA
        /// Get the metadata for this clip's image at the given time.
        ///
        /// The set is filled in by fetchMetadata() the first time a given time is asked for
        /// and is then cached, so repeated calls for the same time do not re-derive it. A
        /// reference is added for the caller, which must call releaseReference() on the
        /// returned set once it is done with it, as it must for the images from getImage().
        ///
        /// The time is an exact key, so pass the same time value that is passed to
        /// getImage() rather than a separately rounded or scaled one.
        ///
        /// The cache is bounded, and is dropped in its entirety once it is full. Dropping it
        /// only releases the reference the cache itself holds, so a set the caller still
        /// holds a reference to remains valid until that reference is released.
        MetadataSet *getMetadata(OfxTime time);

        /// Drop every cached metadata set, so that the next getMetadata() for a given time
        /// calls fetchMetadata() again. Call this when the state the metadata is derived
        /// from has changed.
        ///
        /// This drops this clip's cached sets and, for an input clip, those of its effect's
        /// output clip as well, which holds copies derived from it. It does not reach the
        /// effects downstream of this one, whose input clips have cached what this effect
        /// derived, so a host must call Instance::invalidateMetadata() on those itself, as
        /// it is the only thing that knows the graph.
        void invalidateMetadata();
#     endif // OFX_SUPPORTS_METADATA

#     ifdef OFX_EXTENSIONS_NUKE
                             
        /// override this to fill in the given image plane at the given time.
        /// The bounds of the image on the image plane should be
        /// 'appropriate', typically the value returned in getRegionsOfInterest
        /// on the effect instance.
        /// Outside a render call, the optionalBounds should
        /// be 'appropriate' for the image.
        /// If bounds is not null, fetch the indicated section of the canonical image plane.
        ///
        /// This function implements both V1 of the image plane suite and V2. In the V1 the parameter view was not present and
        /// will be passed -1, indicating that you should on your own retrieve the correct index of the view at which the render called was issues
        /// by using thread local storage. In V2 the view index will be correctly set with a value >= 0.
        ///
        virtual ImageEffect::Image* getImagePlane(OfxTime time, int view, const std::string& plane,const OfxRectD *optionalBounds) = 0;
                    
        /// override this to return the rod on the clip for the given view
        virtual OfxRectD getRegionOfDefinition(OfxTime time, int view) const = 0;
                             
#     endif

#     ifdef OFX_SUPPORTS_OPENGLRENDER
        /// override this to fill in the OpenGL texture at the given time.
        /// The bounds of the image on the image plane should be 
        /// 'appropriate', typically the value returned in getRegionsOfInterest
        /// on the effect instance. Outside a render call, the optionalBounds should
        /// be 'appropriate' for the.
        /// If bounds is not null, fetch the indicated section of the canonical image plane.
        virtual ImageEffect::Texture* loadTexture(OfxTime time, const char *format, const OfxRectD *optionalBounds) = 0;
#     endif
#     ifdef OFX_EXTENSIONS_VEGAS
        /// override this to fill in the image at the given time from a specific view
        /// (using the standard callback gets you the current view being rendered, @see getImage).
        /// The bounds of the image on the image plane should be 
        /// 'appropriate', typically the value returned in getRegionsOfInterest
        /// on the effect instance. Outside a render call, the optionalBounds should
        /// be 'appropriate' for the.
        /// If bounds is not null, fetch the indicated section of the canonical image plane.
        virtual ImageEffect::Image* getStereoscopicImage(OfxTime time, int view, const OfxRectD *optionalBounds) = 0;
#     endif

#     if defined(OFX_EXTENSIONS_VEGAS) || defined(OFX_EXTENSIONS_NUKE)
        /// override this to set the view to be returned by getImage()
        /// This is called by Instance::renderAction() for each clip, before calling
        /// kOfxImageEffectActionRender on the Instance.
        /// The view number has to be stored in the Clip, so this is typically not thread-safe,
        /// except if thread-local storage is used.
        virtual void setView(int view) = 0;
#     endif

        /// override this to return the rod on the clip
        virtual OfxRectD getRegionOfDefinition(OfxTime time) const = 0;

        /// given the colour component, find the nearest set of supported colour components
        /// override this for extra wierd custom component depths
        virtual const std::string &findSupportedComp(const std::string &s) const;

#     ifdef OFX_SUPPORTS_METADATA
      protected :
        /// Override this to populate 'metadata' with the metadata this clip's effect
        /// contributes for the image at 'time'. The default implementation derives the
        /// metadata of an output clip from the effect's inputs, and adds nothing for an
        /// input clip, so a host must override this to supply the metadata an input clip
        /// carries, typically that of whatever it is connected to.
        virtual void fetchMetadata(OfxTime time, Property::Set &metadata);
#     endif // OFX_SUPPORTS_METADATA

      private :
        /// hide copy construction, as the ctor registers 'this' as a property get hook
        ClipInstance(const ClipInstance &);
      };

      
      /// instance of an image inside an image effect
      class ImageBase : public Property::Set {
      protected :
        /// called during ctors to get bits from the clip props into ours
        void getClipBits(ClipInstance& instance);
        int _referenceCount; ///< reference count on this image
#       ifdef OFX_SUPPORTS_METADATA
        ClipInstance *_fetchedClip; ///< clip this image was fetched from, not owned, NULL if it was not fetched from one
        OfxTime _fetchedTime;       ///< time this image was fetched at, only meaningful if _fetchedClip is set
#       endif

      public:
        // default constructor
        virtual ~ImageBase();
        
        /// basic ctor, makes empty property set but sets not value
        ImageBase();

        /// construct from a clip instance, but leave the
        /// filling it to the calling code via the propery set
        explicit ImageBase(ClipInstance& instance);

        // Render Scale (renderScaleX,renderScaleY) -
        //
        // The proxy render scale currently being applied.
        // ------
        // Bounds (bx1,by1,bx2,by2) -
        //
        // The bounds of an image's pixels. The bounds, in PixelCoordinates, are of the 
        // addressable pixels in an image's data pointer. The order of the values is 
        // x1, y1, x2, y2. X values are x1 &lt;= X &lt; x2 Y values are y1 &lt;= Y &lt; y2 
        // ------
        // ROD (rodx1,rody1,rodx2,rody2) -
        //
        // The full region of definition. The ROD, in PixelCoordinates, are of the 
        // addressable pixels in an image's data pointer. The order of the values is 
        // x1, y1, x2, y2. X values are x1 &lt;= X &lt; x2 Y values are y1 &lt;= Y &lt; y2 
        // ------
        // Row Bytes -
        //
        // The number of bytes in a row of an image.
        // ------
        // Field -
        //
        // kOfxImageFieldNone - the image is an unfielded frame
        // kOfxImageFieldBoth - the image is fielded and contains both interlaced fields
        // kOfxImageFieldLower - the image is fielded and contains a single field, being the lower field (rows 0,2,4...)
        // kOfxImageFieldUpper - the image is fielded and contains a single field, being the upper field (rows 1,3,5...)        
        // ------
        // Unique Identifier -
        //
        // Uniquely labels an image. This is host set and allows a plug-in to differentiate between images. This is 
        // especially useful if a plugin caches analysed information about the image (for example motion vectors). The 
        // plugin can label the cached information with this identifier. If a user connects a different clip to the 
        // analysed input, or the image has changed in some way then the plugin can detect this via an identifier change
        // and re-evaluate the cached information. 

        // construction based on clip instance
        ImageBase(ClipInstance& instance,     // construct from clip instance taking pixel depth, components, pre mult and aspect ratio
              double renderScaleX, 
              double renderScaleY,
              const OfxRectI &bounds,
              const OfxRectI &rod,
              int rowBytes,
              std::string field,
              std::string uniqueIdentifier);

        // OfxImageClipHandle getHandle();
        OfxPropertySetHandle getPropHandle() const { return Property::Set::getHandle(); }

        /// get the bounds of the pixels in memory
        OfxRectI getBounds() const;

        /// get the full region of this image
        OfxRectI getROD() const;

        /// release the reference count, which, if zero, deletes this
        void releaseReference();

        /// add a reference to this image
        void addReference() {_referenceCount++;}

#       ifdef OFX_SUPPORTS_METADATA
        /// record the clip and time this image was fetched for, so that an image handle
        /// can later be resolved back to the clip and time its metadata belongs to.
        /// The clip is held as a bare pointer, so it must outlive every image it vends.
        /// Each fetch overwrites the record. ofxImageEffect.h requires clipGetImage() to
        /// return a separate image handle per fetch even for identical arguments, sharing
        /// pixel data by reference counting the buffer rather than the image object, so a
        /// conforming getImage() override returns a distinct object per call and the record
        /// is never contended. A host that reuses one image object across fetches at
        /// different times or from different clips breaks that requirement, and this
        /// record, like the image's own bounds, data pointer and unique identifier, then
        /// describes only the most recent fetch.
        void setFetchedFor(ClipInstance& instance, OfxTime time);

        /// the clip this image was fetched from, NULL if it was not fetched from one
        ClipInstance *getFetchedClip() const {return _fetchedClip;}

        /// the time this image was fetched at, only meaningful if getFetchedClip() is not NULL
        OfxTime getFetchedTime() const {return _fetchedTime;}
#       endif // OFX_SUPPORTS_METADATA
      };

      /// instance of an image inside an image effect
      class Image : public ImageBase {
      public:
        // default constructor
        virtual ~Image();
        
        /// basic ctor, makes empty property set but sets not value
        Image();

        /// construct from a clip instance, but leave the
        /// filling it to the calling code via the propery set
        explicit Image(ClipInstance& instance);

        // Render Scale (renderScaleX,renderScaleY) -
        //
        // The proxy render scale currently being applied.
        // ------
        // Data -
        //
        // The pixel data pointer of an image.
        // ------
        // Bounds (bx1,by1,bx2,by2) -
        //
        // The bounds of an image's pixels. The bounds, in PixelCoordinates, are of the 
        // addressable pixels in an image's data pointer. The order of the values is 
        // x1, y1, x2, y2. X values are x1 &lt;= X &lt; x2 Y values are y1 &lt;= Y &lt; y2 
        // ------
        // ROD (rodx1,rody1,rodx2,rody2) -
        //
        // The full region of definition. The ROD, in PixelCoordinates, are of the 
        // addressable pixels in an image's data pointer. The order of the values is 
        // x1, y1, x2, y2. X values are x1 &lt;= X &lt; x2 Y values are y1 &lt;= Y &lt; y2 
        // ------
        // Row Bytes -
        //
        // The number of bytes in a row of an image.
        // ------
        // Field -
        //
        // kOfxImageFieldNone - the image is an unfielded frame
        // kOfxImageFieldBoth - the image is fielded and contains both interlaced fields
        // kOfxImageFieldLower - the image is fielded and contains a single field, being the lower field (rows 0,2,4...)
        // kOfxImageFieldUpper - the image is fielded and contains a single field, being the upper field (rows 1,3,5...)        
        // ------
        // Unique Identifier -
        //
        // Uniquely labels an image. This is host set and allows a plug-in to differentiate between images. This is 
        // especially useful if a plugin caches analysed information about the image (for example motion vectors). The 
        // plugin can label the cached information with this identifier. If a user connects a different clip to the 
        // analysed input, or the image has changed in some way then the plugin can detect this via an identifier change
        // and re-evaluate the cached information. 

        // construction based on clip instance
        Image(ClipInstance& instance,     // construct from clip instance taking pixel depth, components, pre mult and aspect ratio
              double renderScaleX, 
              double renderScaleY,
              void* data,
              const OfxRectI &bounds,
              const OfxRectI &rod,
              int rowBytes,
              std::string field,
              std::string uniqueIdentifier);
      };

#   ifdef OFX_SUPPORTS_OPENGLRENDER
      /// instance of an OpenGL texture inside an image effect
      class Texture : public ImageBase {
      public:
        // default constructor
        virtual ~Texture();
        
        /// basic ctor, makes empty property set but sets not value
        Texture();

        /// construct from a clip instance, but leave the
        /// filling it to the calling code via the propery set
        explicit Texture(ClipInstance& instance);

        // Render Scale (renderScaleX,renderScaleY) -
        //
        // The proxy render scale currently being applied.
        // ------
        // Index -
        //
        // The texture id (cast to GLuint).
        // ------
        // Target -
        //
        // The texture target (cast to GLenum).
        // ------
        // Bounds (bx1,by1,bx2,by2) -
        //
        // The bounds of an image's pixels. The bounds, in PixelCoordinates, are of the 
        // addressable pixels in an image's data pointer. The order of the values is 
        // x1, y1, x2, y2. X values are x1 &lt;= X &lt; x2 Y values are y1 &lt;= Y &lt; y2 
        // ------
        // ROD (rodx1,rody1,rodx2,rody2) -
        //
        // The full region of definition. The ROD, in PixelCoordinates, are of the 
        // addressable pixels in an image's data pointer. The order of the values is 
        // x1, y1, x2, y2. X values are x1 &lt;= X &lt; x2 Y values are y1 &lt;= Y &lt; y2 
        // ------
        // Row Bytes -
        //
        // The number of bytes in a row of an image.
        // ------
        // Field -
        //
        // kOfxImageFieldNone - the image is an unfielded frame
        // kOfxImageFieldBoth - the image is fielded and contains both interlaced fields
        // kOfxImageFieldLower - the image is fielded and contains a single field, being the lower field (rows 0,2,4...)
        // kOfxImageFieldUpper - the image is fielded and contains a single field, being the upper field (rows 1,3,5...)        
        // ------
        // Unique Identifier -
        //
        // Uniquely labels an image. This is host set and allows a plug-in to differentiate between images. This is 
        // especially useful if a plugin caches analysed information about the image (for example motion vectors). The 
        // plugin can label the cached information with this identifier. If a user connects a different clip to the 
        // analysed input, or the image has changed in some way then the plugin can detect this via an identifier change
        // and re-evaluate the cached information. 

        // construction based on clip instance
        Texture(ClipInstance& instance,     // construct from clip instance taking pixel depth, components, pre mult and aspect ratio
                double renderScaleX,
                double renderScaleY,
                int index,
                int target,
                const OfxRectI &bounds,
                const OfxRectI &rod,
                int rowBytes,
                std::string field,
                std::string uniqueIdentifier);
      };
#   endif
    } // Memory

  } // Host

} // OFX

#endif // OFX_CLIP_H
